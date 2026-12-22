// entrada.cpp — Teclado, trackball y táctil del T-Deck Plus para LVGL.
// Nada de lo que se teclea se escribe en Serial ni en logs.
#include <Arduino.h>
#include <algorithm>
#include <Wire.h>
#include <TouchDrvGT911.hpp>
#include "mbedtls/platform_util.h"
#include "board.h"
#include "borde.h"
#include "entrada.h"
#include "memoria.h"
#include "teclado.h"
#include "textos.h"
#include "utf8.h"

// Las teclas lógicas de teclado.cpp tienen los mismos valores que las de LVGL.
static_assert((uint32_t)TK_BORRAR == (uint32_t)LV_KEY_BACKSPACE, "TK_BORRAR");
static_assert((uint32_t)TK_SIGUIENTE == (uint32_t)LV_KEY_NEXT, "TK_SIGUIENTE");
static_assert((uint32_t)TK_INTRO == (uint32_t)LV_KEY_ENTER, "TK_INTRO");
static_assert((uint32_t)TK_ANTERIOR == (uint32_t)LV_KEY_PREV, "TK_ANTERIOR");
static_assert((uint32_t)TK_SALIR == (uint32_t)LV_KEY_ESC, "TK_SALIR");

// ---------------------------------------------------------------------------
// Estado común
// ---------------------------------------------------------------------------
static lv_indev_t *s_kb_indev = nullptr;      // teclado (keypad)
static lv_indev_t *s_bola_kp = nullptr;       // trackball en modo navegación (keypad)
static lv_indev_t *s_raton = nullptr;         // trackball en modo ratón (pointer)
static lv_indev_t *s_tactil_indev = nullptr;  // pantalla táctil (pointer)
static lv_obj_t *s_cursor = nullptr;
static lv_group_t *s_grupo = nullptr;
static ModoBola s_modo_bola = BOLA_RATON;
static volatile Accion s_accion = ACC_NINGUNA;
static uint32_t s_ult_actividad = 0;
static uint32_t s_ult_tecla = 0;

static void pedir_accion(Accion a) { s_accion = a; }

// «Teclado y ratón» (V6): las teclas van a una cola propia (para el ordenador), la bola se lee en crudo (sin
// flechita, sin clic largo) y deslizar el dedo no es Atrás. Solo Alt+C (Salir) sigue siendo del T-Deck. Su estado
// va en la PSRAM (mem_reservar: se borra al soltarlo, porque la cola lleva lo tecleado); en la RAM interna fija solo
// queda este puntero. Encendido = s_eh no es nullptr.
struct EstadoHid;
static EstadoHid *s_eh = nullptr;
#define s_hid (s_eh != nullptr)
static void hid_meter(uint32_t k);

// Teclado en pantalla: dónde empieza (para el gesto de cerrarlo) y el último toque nuevo (para «tocar fuera»).
static int16_t s_zona_teclado = 0;
static bool s_toque_nuevo = false;
static lv_point_t s_toque = {0, 0};
static uint32_t s_toque_ms = 0;
void entrada_set_zona_teclado(int16_t y) { s_zona_teclado = y; }
static void apuntar_toque(int16_t x, int16_t y)
{
    s_toque.x = x;
    s_toque.y = y;
    s_toque_ms = millis();
    s_toque_nuevo = true;
}
bool entrada_tomar_toque(lv_point_t *p, uint32_t *ms)
{
    if (!s_toque_nuevo) return false;
    s_toque_nuevo = false;
    *p = s_toque;
    *ms = s_toque_ms;
    return true;
}
static void actividad() { s_ult_actividad = millis(); }

Accion entrada_tomar_accion()
{
    Accion a = s_accion;
    s_accion = ACC_NINGUNA;
    return a;
}

uint32_t entrada_ultima_actividad() { return s_ult_actividad; }
void entrada_marcar_actividad() { actividad(); }
uint32_t entrada_ultima_tecla() { return s_ult_tecla; }

static lv_obj_t *foco_actual()
{
    return s_grupo ? lv_group_get_focused(s_grupo) : nullptr;
}

static bool es_texto(lv_obj_t *o)
{
    return o && lv_obj_check_type(o, &lv_textarea_class) && !lv_obj_has_flag(o, FLAG_SOLO_LEER);
}

static bool foco_es_texto() { return es_texto(foco_actual()); }

static bool texto_vacio(lv_obj_t *ta)
{
    const char *t = lv_textarea_get_text(ta);
    return !t || t[0] == 0;
}

// Si el texto de un campo no fuese UTF-8 válido, LVGL podría escribir fuera de él
// al borrar o insertar (eso colgaba el T-Deck). Aquí se repara ANTES de tocarlo:
// cada byte inválido pasa a ser '?'. La copia temporal se borra de la RAM
// (en fases futuras el campo puede contener una contraseña).
void entrada_texto_seguro(lv_obj_t *ta)
{
    if (!es_texto(ta)) return;
    const char *t = lv_textarea_get_text(ta);
    if (!t || utf8_valido(t)) return;
    uint32_t cursor = lv_textarea_get_cursor_pos(ta);
    size_t n = strlen(t);
    char *copia = (char *)mem_datos(n + 1);   // PSRAM; se borra antes de free
    if (!copia) {
        lv_textarea_set_text(ta, "");
        return;
    }
    memcpy(copia, t, n + 1);
    utf8_sanear(copia);
    lv_textarea_set_text(ta, copia);
    size_t largo = utf8_longitud(copia);
    lv_textarea_set_cursor_pos(ta, cursor > largo ? (int32_t)largo : (int32_t)cursor);
    mbedtls_platform_zeroize(copia, n + 1);
    free(copia);
}

// Cola de teclas lógicas (códigos LV_KEY_* o caracteres Unicode).
struct ColaTeclas {
    uint32_t v[24];
    uint8_t ini = 0, fin = 0;
    bool vacia() const { return ini == fin; }
    void meter(uint32_t k)
    {
        uint8_t sig = (fin + 1) % 24;
        if (sig != ini) { v[fin] = k; fin = sig; }
    }
    uint32_t sacar()
    {
        uint32_t k = v[ini];
        ini = (ini + 1) % 24;
        return k;
    }
    void vaciar() { ini = fin = 0; }
};

// Un párrafo con el foco que no se ve entero en su caja (un aviso largo en poco sitio): S/W y la bola lo recorren a
// trozos, dejando una línea de la vista anterior, antes de pasar al siguiente. Si no, las líneas del medio no se
// verían nunca sin el dedo. Devuelve true si ha desplazado (la tecla ya no mueve el foco).
static bool desplazar_parrafo(lv_obj_t *f, bool abajo)
{
    if (!f || !lv_obj_check_type(f, &lv_label_class)) return false;
    lv_obj_t *p = lv_obj_get_parent(f);
    if (!p || !lv_obj_has_flag(p, LV_OBJ_FLAG_SCROLLABLE)) return false;
    if (abajo ? lv_obj_get_scroll_bottom(p) <= 0 : lv_obj_get_scroll_top(p) <= 0) return false;
    lv_area_t a, c;
    lv_obj_get_coords(f, &a);
    lv_obj_get_coords(p, &c);
    lv_coord_t v1 = c.y1 + lv_obj_get_style_pad_top(p, LV_PART_MAIN);
    lv_coord_t v2 = c.y2 - lv_obj_get_style_pad_bottom(p, LV_PART_MAIN);
    lv_coord_t falta = abajo ? a.y2 - v2 : v1 - a.y1;
    if (falta <= 1) return false;
    lv_coord_t linea = lv_font_get_line_height(lv_obj_get_style_text_font(f, LV_PART_MAIN));
    lv_coord_t paso = v2 - v1 - linea;   // (con poco sitio, al menos una línea)
    if (paso < linea) paso = linea;
    lv_coord_t d = falta < paso ? falta : paso;
    lv_obj_scroll_by_bounded(p, 0, abajo ? -d : d, LV_ANIM_OFF);
    return true;
}

// Convierte una tecla lógica en la tecla que recibe LVGL según dónde está el foco.
// Devuelve 0 si la tecla se ha convertido en una acción (Atrás, Salir) o se ignora.
static uint32_t traducir_tecla(uint32_t k)
{
    lv_obj_t *f = foco_actual();
    bool texto = es_texto(f);
    if (texto) entrada_texto_seguro(f);

    switch (k) {
    case LV_KEY_ESC:
        pedir_accion(ACC_SALIR);
        return 0;
    case LV_KEY_BACKSPACE:
        if (!texto || texto_vacio(f)) {
            pedir_accion(ACC_ATRAS);
            return 0;
        }
        return LV_KEY_BACKSPACE;   // LVGL borra el carácter entero (el texto ya es válido)
    case LV_KEY_NEXT:
    case LV_KEY_PREV:
        if (!texto && desplazar_parrafo(f, k == LV_KEY_NEXT)) return 0;
        return k;
    case LV_KEY_ENTER:
    case LV_KEY_LEFT:
    case LV_KEY_RIGHT:
    case LV_KEY_UP:
    case LV_KEY_DOWN:
        return k;
    default:
        break;
    }
    if (texto) {
        // LVGL no quiere el número Unicode sino los bytes UTF-8 (ñ = C3 B1 -> 0xB1C3).
        if (k >= 0x80) return utf8_empaquetar_lvgl(k);
        return k;
    }
    // Fuera de un campo de texto: W/A = anterior, S/D/Espacio = siguiente.
    switch (k) {
    case 'w': case 'W': case 'a': case 'A':
        return desplazar_parrafo(f, false) ? 0 : LV_KEY_PREV;
    case 's': case 'S': case 'd': case 'D': case ' ':
        return desplazar_parrafo(f, true) ? 0 : LV_KEY_NEXT;
    default:
        return 0;
    }
}

// ---------------------------------------------------------------------------
// Teclado I2C (0x55). Aquí solo se lee; lo que significa cada tecla lo decide
// teclado.cpp (mapa, ñ, tildes, persistentes, pulsación larga, tecla muerta).
// ---------------------------------------------------------------------------
#define KB_ADDR          0x55
#define KB_CMD_LUZ       0x01
#define KB_CMD_MODO_RAW  0x03
#define KB_CMD_MODO_KEY  0x04

static ModoTeclado s_kb_modo = TEC_NO_DETECTADO;
static uint32_t s_kb_reintento_ms = 0;
static uint8_t s_kb_errores = 0;
static uint8_t s_det_cand[KB_COLS] = {0};
static bool s_det_pendiente = false;
static ColaTeclas s_cola_kb;
static uint8_t s_i2c_bytes[KB_COLS] = {0};
static uint8_t s_i2c_n = 0;

ModoTeclado entrada_modo_teclado() { return s_kb_modo; }
bool entrada_tecla_muerta_pendiente() { return teclado_muerta_pendiente(); }
EstadoMod entrada_estado_mod(Modificador m) { return teclado_estado_mod(m); }
void entrada_set_estado_mod(Modificador m, EstadoMod e) { teclado_set_estado_mod(m, e); }
void entrada_aviso_tocado(Modificador m) { teclado_aviso_tocado(m); }
const char *entrada_nombre_tecla(uint8_t c, uint8_t r) { return teclado_nombre(c, r); }

void entrada_ultima_lectura_i2c(uint8_t bytes[5], uint8_t *n)
{
    memcpy(bytes, s_i2c_bytes, KB_COLS);
    if (n) *n = s_i2c_n;
}

// --- Diagnóstico: eventos de teclas (solo en modo captura) ------------------
static bool s_captura = false;
static EventoTecla s_eventos[16];
static uint8_t s_ev_ini = 0, s_ev_fin = 0;

// Tecla del micrófono (Grabadora, 0.7.8): solo se cuenta; ui_grabadora.cpp la recoge en su pantalla.
static volatile uint8_t s_micros = 0;

uint8_t entrada_tomar_micro()
{
    uint8_t k = s_micros;
    s_micros = 0;
    return k;
}

void entrada_simular_micro()
{
    if (s_micros < 9) s_micros = s_micros + 1;
}

// Dos pulsaciones seguidas: el atajo para grabar desde cualquier pantalla (teclado.cpp, mic_doble_*).
static MicDoble s_mic2 = {0, 0, 0};

static void micro_pulsado(uint32_t ahora)
{
    if (mic_doble_pulsar(s_mic2, ahora, luz_tragar(LUZ_TECLA, true))) entrada_simular_micro();
}

uint8_t entrada_tomar_micro_doble(bool *primera_tragada) { return mic_doble_tomar(s_mic2, primera_tragada); }

void entrada_simular_micro_tecla(uint32_t ahora) { micro_pulsado(ahora); }

uint32_t entrada_prueba_tecla(uint32_t k) { return traducir_tecla(k); }

static void registrar(uint8_t origen, uint8_t col, uint8_t fila, uint8_t mods, uint8_t byte, uint32_t res)
{
    if (res == RES_MICRO) micro_pulsado(millis());
    if (!s_captura) return;
    uint8_t sig = (s_ev_fin + 1) % 16;
    if (sig == s_ev_ini) s_ev_ini = (s_ev_ini + 1) % 16;   // lleno: se pierde el más viejo
    s_eventos[s_ev_fin] = EventoTecla{origen, col, fila, mods, byte, res};
    s_ev_fin = sig;
}

void entrada_set_captura(bool activa)
{
    s_captura = activa;
    s_ev_ini = s_ev_fin = 0;
    s_cola_kb.vaciar();
}

bool entrada_tomar_evento(EventoTecla *e)
{
    if (s_ev_ini == s_ev_fin) return false;
    *e = s_eventos[s_ev_ini];
    s_ev_ini = (s_ev_ini + 1) % 16;
    return true;
}

static bool kb_escribir(uint8_t cmd)
{
    Wire.beginTransmission(KB_ADDR);
    Wire.write(cmd);
    return Wire.endTransmission() == 0;
}

// Luz del teclado. Con Alt mantenido lo hace el propio firmware del teclado;
// con Alt persistente (tocado y soltado) lo hacemos nosotros con su comando 0x01.
static bool s_luz = false;
static void luz_teclado_alternar()
{
    s_luz = !s_luz;
    Wire.beginTransmission(KB_ADDR);
    Wire.write(KB_CMD_LUZ);
    Wire.write(s_luz ? 127 : 0);
    Wire.endTransmission();
}

// Para la linterna (Fase 5): encender o apagar la luz del teclado.
bool entrada_luz_teclado(bool encendida)
{
    if (s_luz != encendida) luz_teclado_alternar();
    return s_luz;
}

bool entrada_luz_teclado_encendida() { return s_luz; }

// Lo que produce teclado.cpp: teclas a la cola, eventos al diagnóstico, luz.
static void salida_tecla(uint32_t k)
{
    s_cola_kb.meter(k);
    s_ult_tecla = millis();
}
static const SalidaTeclado SALIDA = {salida_tecla, registrar, luz_teclado_alternar};

static void kb_probar()
{
    s_kb_reintento_ms = millis();
    Wire.beginTransmission(KB_ADDR);
    if (Wire.endTransmission() != 0) {
        s_kb_modo = TEC_NO_DETECTADO;
        return;
    }
    s_kb_errores = 0;
    s_det_pendiente = false;
    teclado_reiniciar();
    // Pedir el modo raw. Si el firmware del teclado es antiguo, lo ignora.
    kb_escribir(KB_CMD_MODO_RAW);
    s_kb_modo = TEC_DETECTANDO;
}

static void kb_sondear()
{
    uint32_t ahora_ms = millis();
    if (s_kb_modo == TEC_NO_DETECTADO) {
        // El teclado necesita ~500 ms tras encender los periféricos; se reintenta cada 2 s.
        if (ahora_ms > 700 && ahora_ms - s_kb_reintento_ms > 2000) kb_probar();
        return;
    }

    uint8_t buf[KB_COLS] = {0};
    uint8_t pedir = (s_kb_modo == TEC_TECLA_MUERTA) ? 1 : KB_COLS;
    uint32_t t0 = millis();
    uint8_t n = Wire.requestFrom((uint8_t)KB_ADDR, pedir);
    for (uint8_t i = 0; i < n && i < KB_COLS; i++) buf[i] = Wire.read();
    while (Wire.available()) Wire.read();
    s_i2c_n = n;
    memcpy(s_i2c_bytes, buf, KB_COLS);
    if (n == 0) {
        if (++s_kb_errores > 10) s_kb_modo = TEC_NO_DETECTADO;
        return;
    }
    s_kb_errores = 0;
    const ConfigAcc &acc = ajustes_acc();

    switch (s_kb_modo) {
    case TEC_TECLA_MUERTA:
        if (buf[0]) actividad();   // (también el $ de la tecla muerta, que aún no escribe nada)
        teclado_byte(buf[0], millis(), acc, SALIDA);
        break;

    case TEC_RAW:
        if (n == KB_COLS) {
            // Cualquier tecla recién pulsada cuenta como uso, también Mayús, Alt o Sym solas y las de pulsación
            // larga, que aún no han escrito nada (V3: escribiendo por USB, cualquier tecla cancela).
            static uint8_t antes[KB_COLS] = {0};
            for (uint8_t i = 0; i < KB_COLS; i++)
                if (buf[i] & (uint8_t)~antes[i]) actividad();
            memcpy(antes, buf, KB_COLS);
            teclado_raw(buf, millis(), acc, SALIDA);
        }
        break;

    case TEC_DETECTANDO: {
        // ¿Hay modo raw? Se decide con la primera tecla:
        //  - firmware antiguo: devuelve 1 byte, o bytes imposibles en raw (bit 7),
        //    o un carácter que desaparece en la lectura siguiente;
        //  - modo raw: el mismo estado de la matriz se repite mientras la tecla está pulsada.
        bool imposible = (n < KB_COLS) || (millis() - t0 > 25);
        for (uint8_t i = 0; i < n; i++) if (buf[i] & 0x80) imposible = true;
        if (imposible) {
            s_kb_modo = TEC_TECLA_MUERTA;
            kb_escribir(KB_CMD_MODO_KEY);
            if (buf[0] < 0x80) teclado_byte(buf[0], millis(), acc, SALIDA);
            break;
        }
        bool algo = false;
        for (uint8_t i = 0; i < KB_COLS; i++) if (buf[i]) algo = true;
        if (!s_det_pendiente) {
            if (algo) {
                memcpy(s_det_cand, buf, KB_COLS);
                s_det_pendiente = true;
            }
            break;
        }
        s_det_pendiente = false;
        if (memcmp(buf, s_det_cand, KB_COLS) == 0 || (buf[0] != 0 && algo)) {
            s_kb_modo = TEC_RAW;                 // el estado persiste: es la matriz
            teclado_reiniciar();
            teclado_raw(buf, millis(), acc, SALIDA);
        } else {
            s_kb_modo = TEC_TECLA_MUERTA;        // era un carácter suelto
            kb_escribir(KB_CMD_MODO_KEY);
            teclado_byte(s_det_cand[0], millis(), acc, SALIDA);
        }
        break;
    }
    default:
        break;
    }
}

// Lectura de teclas para LVGL: cada tecla = una pulsación y una liberación.
static void leer_teclado(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    static bool pulsada = false;
    static uint32_t ultima = 0;
    (void)drv;
    if (pulsada) {
        pulsada = false;
        data->state = LV_INDEV_STATE_RELEASED;
        data->key = ultima;
        data->continue_reading = !s_cola_kb.vacia();
        return;
    }
    kb_sondear();
    data->state = LV_INDEV_STATE_RELEASED;
    data->key = ultima;
    while (!s_cola_kb.vacia()) {
        uint32_t k = s_cola_kb.sacar();
        actividad();
        if (luz_tragar(LUZ_TECLA, true)) continue;   // (V8) con la luz apagada al grabar, solo la enciende
        if (s_captura) {                        // prueba de teclado: las teclas no actúan
            if (k == LV_KEY_ESC) pedir_accion(ACC_SALIR);
            continue;
        }
        if (s_hid) {                            // «Teclado y ratón»: al ordenador (salvo Alt+C, que sale)
            if (k == LV_KEY_ESC) pedir_accion(ACC_SALIR);
            else if (k != LV_KEY_NEXT && k != LV_KEY_PREV) hid_meter(k);   // (Alt+W/S: nada)
            continue;
        }
        k = traducir_tecla(k);
        if (k) {
            ultima = k;
            pulsada = true;
            data->state = LV_INDEV_STATE_PRESSED;
            data->key = k;
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Trackball
// ---------------------------------------------------------------------------
static volatile int16_t s_tb_arriba = 0, s_tb_abajo = 0, s_tb_izq = 0, s_tb_der = 0;
static void IRAM_ATTR isr_arriba() { s_tb_arriba++; }
static void IRAM_ATTR isr_abajo() { s_tb_abajo++; }
static void IRAM_ATTR isr_izq() { s_tb_izq++; }
static void IRAM_ATTR isr_der() { s_tb_der++; }

static int32_t s_acc_x = 0, s_acc_y = 0;     // movimiento acumulado (pulsos)
static uint32_t s_ult_mov_ms = 0;
static bool s_btn_abajo = false;
static bool s_btn_largo = false;
static uint32_t s_btn_t = 0;
static uint32_t s_ult_clic_suelta = 0;
static uint8_t s_clics = 0;                  // clics cortos pendientes
static const uint32_t PULSACION_LARGA_MS = 700;

// Lee los pulsos de la bola y el botón. Se llama desde las dos lecturas de la bola.
static void bola_sondear()
{
    noInterrupts();
    int16_t ar = s_tb_arriba, ab = s_tb_abajo, iz = s_tb_izq, de = s_tb_der;
    s_tb_arriba = s_tb_abajo = s_tb_izq = s_tb_der = 0;
    interrupts();
    if (ar || ab || iz || de) {
        s_ult_mov_ms = millis();
        actividad();
        if (luz_tragar(LUZ_MOVER, true)) ar = ab = iz = de = 0;   // (V8) solo enciende la luz
    }
    s_acc_x += de - iz;
    s_acc_y += ab - ar;

    uint32_t ahora = millis();
    bool abajo = digitalRead(BOARD_BOOT_PIN) == LOW;
    if (!s_btn_abajo && luz_tragar(LUZ_BOTON, abajo)) {   // (V8) la pulsación entera solo enciende la luz
        if (abajo) actividad();
        return;
    }
    if (abajo && !s_btn_abajo) {
        s_btn_abajo = true;
        s_btn_largo = false;
        s_btn_t = ahora;
        actividad();
    } else if (abajo && s_btn_abajo) {
        if (s_hid) return;   // «Teclado y ratón»: mantenerla pulsada es arrastrar (ni menú ni clic del T-Deck)
        if (!s_btn_largo && ahora - s_btn_t >= PULSACION_LARGA_MS) {
            s_btn_largo = true;
            pedir_accion(ACC_INICIO);
        }
    } else if (!abajo && s_btn_abajo) {
        s_btn_abajo = false;
        if (s_hid) return;   // (el clic es del ordenador: lo lee entrada_hid_bola)
        const ConfigAcc &acc = ajustes_acc();
        bool repetido = acc.rebote_ms && s_ult_clic_suelta && s_btn_t - s_ult_clic_suelta < acc.rebote_ms;
        if (!s_btn_largo && !repetido && ahora - s_btn_t > 15 && s_clics < 3) {
            s_clics++;
            s_ult_clic_suelta = ahora;
        }
    }
}

// Modo ratón: flechita con aceleración. El clic se entrega al soltar
// (así la pulsación larga no pulsa nada).
static lv_coord_t s_rx = 160, s_ry = 120;
// Desplazar en los bordes: su estado en la PSRAM (aquí solo el puntero); las pruebas lo apagan mientras lo mueven.
static BordeEstado *s_borde = nullptr;
void entrada_prueba_borde(bool si)
{
    if (!s_borde) s_borde = (BordeEstado *)mem_reservar(sizeof(BordeEstado));
    if (s_borde) s_borde->prueba = si;
}
static void leer_raton(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    static bool pulsado = false;
    // Velocidad: lenta / normal / rápida -> píxeles por pulso (base + aceleración, con tope)
    static const int32_t BASE[3] = {1, 2, 3}, ACEL[3] = {1, 2, 3}, TOPE[3] = {8, 14, 20};
    (void)drv;
    bola_sondear();
    uint8_t v = std::min<uint8_t>(ajustes_acc().vel_bola, 2);
    int32_t dx = s_acc_x, dy = s_acc_y;
    s_acc_x = s_acc_y = 0;
    if (dx || dy) {
        int32_t ax = abs(dx), ay = abs(dy);
        int32_t mx = BASE[v] + std::min<int32_t>(ax * ACEL[v], TOPE[v]);
        int32_t my = BASE[v] + std::min<int32_t>(ay * ACEL[v], TOPE[v]);
        s_rx = constrain(s_rx + dx * mx, 0, 319);
        s_ry = constrain(s_ry + dy * my, 0, 239);
    }
    data->point.x = s_rx;
    data->point.y = s_ry;
    // Desplazar en los bordes (6.9): nunca en «Teclado y ratón» ni con la bola pulsada (arrastrar).
    if (!s_borde) s_borde = (BordeEstado *)mem_reservar(sizeof(BordeEstado));
    if (s_borde) {
        if (s_borde->prueba) borde_reiniciar(*s_borde);   // (una prueba lo mueve a mano)
        else borde_paso(*s_borde, ajustes_borde() && !s_hid && !s_btn_abajo, s_rx, s_ry, millis());
    }
    if (pulsado) {
        pulsado = false;
        data->state = LV_INDEV_STATE_RELEASED;
        return;
    }
    if (s_clics > 0) {
        s_clics--;
        pulsado = true;
        apuntar_toque((int16_t)s_rx, (int16_t)s_ry);
        data->state = LV_INDEV_STATE_PRESSED;
        return;
    }
    data->state = LV_INDEV_STATE_RELEASED;
}

// Modo navegación: la bola mueve el foco (y con él el scroll); clic = Intro.
static ColaTeclas s_cola_bola;
static void leer_bola_navegacion(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    static bool pulsada = false;
    static uint32_t ultima = 0;
    static const int32_t PASOS[3] = {3, 2, 1};   // pulsos por paso de foco: lenta / normal / rápida
    (void)drv;
    if (pulsada) {
        pulsada = false;
        data->state = LV_INDEV_STATE_RELEASED;
        data->key = ultima;
        data->continue_reading = !s_cola_bola.vacia();
        return;
    }
    if (s_hid) {   // «Teclado y ratón»: la bola es del ordenador (la lee entrada_hid_bola)
        data->state = LV_INDEV_STATE_RELEASED;
        data->key = ultima;
        return;
    }
    bola_sondear();
    if (s_modo_bola == BOLA_NAVEGACION) {
        const int32_t PASO = PASOS[std::min<uint8_t>(ajustes_acc().vel_bola, 2)];
        while (s_acc_y <= -PASO) { s_cola_bola.meter(LV_KEY_PREV); s_acc_y += PASO; }
        while (s_acc_y >= PASO) { s_cola_bola.meter(LV_KEY_NEXT); s_acc_y -= PASO; }
        bool texto = foco_es_texto();
        while (s_acc_x <= -PASO) { s_cola_bola.meter(texto ? LV_KEY_LEFT : LV_KEY_PREV); s_acc_x += PASO; }
        while (s_acc_x >= PASO) { s_cola_bola.meter(texto ? LV_KEY_RIGHT : LV_KEY_NEXT); s_acc_x -= PASO; }
        if (millis() - s_ult_mov_ms > 300) s_acc_x = s_acc_y = 0;   // olvidar restos
        while (s_clics > 0) { s_clics--; s_cola_bola.meter(LV_KEY_ENTER); }
    }
    data->state = LV_INDEV_STATE_RELEASED;
    data->key = ultima;
    while (!s_cola_bola.vacia()) {
        ultima = s_cola_bola.sacar();
        lv_obj_t *f = foco_actual();
        if (es_texto(f)) entrada_texto_seguro(f);
        else if ((ultima == LV_KEY_NEXT || ultima == LV_KEY_PREV) && desplazar_parrafo(f, ultima == LV_KEY_NEXT))
            continue;   // (ha recorrido el párrafo largo: no mueve el foco)
        pulsada = true;
        data->state = LV_INDEV_STATE_PRESSED;
        data->key = ultima;
        break;
    }
}

// Flechita del ratón (11 x 17): X = borde negro, O = blanco, . = transparente.
static const char *FLECHA[] = {
    "X..........",
    NO_T("XX........."),
    NO_T("XOX........"),
    NO_T("XOOX......."),
    NO_T("XOOOX......"),
    NO_T("XOOOOX....."),
    NO_T("XOOOOOX...."),
    NO_T("XOOOOOOX..."),
    NO_T("XOOOOOOOX.."),
    NO_T("XOOOOOOOOX."),
    NO_T("XOOOOOXXXXX"),
    NO_T("XOOXOOX...."),
    NO_T("XOX.XOOX..."),
    NO_T("XX..XOOX..."),
    NO_T("X....XOOX.."),
    NO_T(".....XOOX.."),
    NO_T("......XX..."),
};
#define FLECHA_W 11
#define FLECHA_H 17
static uint8_t s_flecha_px[FLECHA_W * FLECHA_H * LV_IMG_PX_SIZE_ALPHA_BYTE];
static lv_img_dsc_t s_flecha_img;

static void crear_cursor()
{
    lv_color_t negro = lv_color_black();
    lv_color_t blanco = lv_color_white();
    uint8_t *p = s_flecha_px;
    for (int y = 0; y < FLECHA_H; y++) {
        for (int x = 0; x < FLECHA_W; x++) {
            char c = FLECHA[y][x];
            lv_color_t col = (c == 'O') ? blanco : negro;
            memcpy(p, &col.full, sizeof(col.full));
            p[LV_IMG_PX_SIZE_ALPHA_BYTE - 1] = (c == '.') ? 0 : 255;
            p += LV_IMG_PX_SIZE_ALPHA_BYTE;
        }
    }
    memset(&s_flecha_img, 0, sizeof(s_flecha_img));
    s_flecha_img.header.cf = LV_IMG_CF_TRUE_COLOR_ALPHA;
    s_flecha_img.header.w = FLECHA_W;
    s_flecha_img.header.h = FLECHA_H;
    s_flecha_img.data_size = sizeof(s_flecha_px);
    s_flecha_img.data = s_flecha_px;

    s_cursor = lv_img_create(lv_scr_act());
    lv_img_set_src(s_cursor, &s_flecha_img);
    lv_indev_set_cursor(s_raton, s_cursor);   // LVGL lo pasa a la capa del sistema (encima de todo)
}

void entrada_set_modo_bola(ModoBola m)
{
    s_modo_bola = m;
    s_acc_x = s_acc_y = 0;
    s_cola_bola.vaciar();
    if (s_raton) lv_indev_enable(s_raton, m == BOLA_RATON);
    if (s_cursor) {
        if (m == BOLA_RATON) lv_obj_clear_flag(s_cursor, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(s_cursor, LV_OBJ_FLAG_HIDDEN);
    }
}

// ---------------------------------------------------------------------------
// Pantalla táctil GT911
// ---------------------------------------------------------------------------
static TouchDrvGT911 s_touch;
static bool s_tactil_ok = false;

bool entrada_tactil_ok() { return s_tactil_ok; }

static void leer_tactil(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    static bool tocando = false;
    static Gesto gesto = GESTO_NADA;
    static int16_t x0 = 0, y0 = 0, ux = 0, uy = 0;
    (void)drv;
    int16_t x[1], y[1];
    bool ahora = false;
    if (s_tactil_ok && s_touch.isPressed() && s_touch.getPoint(x, y, 1) > 0) {
        ahora = true;
        ux = x[0];
        uy = y[0];
        actividad();
    }
    data->point.x = ux;
    data->point.y = uy;
    // (V8) Con la luz apagada al grabar, el toque entero (hasta soltar) solo la enciende.
    if (!tocando && luz_tragar(LUZ_TOQUE, ahora)) {
        data->state = LV_INDEV_STATE_RELEASED;
        return;
    }

    if (ahora && !tocando) {
        tocando = true;
        gesto = GESTO_NADA;
        x0 = ux;
        y0 = uy;
        apuntar_toque(ux, uy);
    }
    if (ahora && tocando && gesto == GESTO_NADA) {
        // Deslizar de izquierda a derecha (Atrás) o hacia abajo sobre el teclado en pantalla (cerrarlo): deja de
        // ser una pulsación (no pulsa el botón ni la tecla de debajo; las teclas actúan al soltar).
        gesto = gesto_en_curso(ux - x0, uy - y0, y0, s_zona_teclado);
        lv_obj_t *act = s_tactil_indev ? s_tactil_indev->proc.types.pointer.act_obj : nullptr;
        // Empezando en un campo de contraseña, deslizar a los lados mueve su texto: no es Atrás.
        if (gesto == GESTO_ATRAS && act && lv_obj_has_flag(act, FLAG_CONTRASENA)) gesto = GESTO_NADA;
        // En «Teclado y ratón», deslizar no es Atrás (para no salir sin querer): se sale con «Salir» o Alt+C.
        if (gesto == GESTO_ATRAS && s_hid) gesto = GESTO_NADA;
        if (gesto != GESTO_NADA) {
            if (act) {
                lv_obj_clear_state(act, LV_STATE_PRESSED);
                // (El teclado es un lv_btnmatrix: así olvida la tecla que se estaba pulsando.)
                if (lv_obj_check_type(act, &lv_keyboard_class)) lv_event_send(act, LV_EVENT_PRESS_LOST, s_tactil_indev);
            }
            lv_indev_reset(s_tactil_indev, nullptr);
            lv_indev_wait_release(s_tactil_indev);
        }
    }
    if (!ahora && tocando) {
        tocando = false;
        if (gesto_completo(gesto, ux - x0, uy - y0))
            pedir_accion(gesto == GESTO_ATRAS ? ACC_ATRAS : ACC_BAJAR_TECLADO);
        gesto = GESTO_NADA;
    }
    data->state = ahora ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

// ---------------------------------------------------------------------------
// Registro en LVGL
// ---------------------------------------------------------------------------
void entrada_iniciar()
{
    // Táctil (igual que en el ejemplo UnitTest de LilyGo).
    s_touch.setPins(-1, BOARD_TOUCH_INT);
    s_tactil_ok = s_touch.begin(Wire, GT911_SLAVE_ADDRESS_L, BOARD_I2C_SDA, BOARD_I2C_SCL)
                  || s_touch.begin(Wire, GT911_SLAVE_ADDRESS_H, BOARD_I2C_SDA, BOARD_I2C_SCL);
    if (s_tactil_ok) {
        s_touch.setMaxCoordinates(320, 240);
        s_touch.setSwapXY(true);
        s_touch.setMirrorXY(false, true);
    }

    // Trackball: un pulso por cada cambio de nivel en cada dirección.
    attachInterrupt(digitalPinToInterrupt(BOARD_TBOX_G01), isr_arriba, CHANGE);
    attachInterrupt(digitalPinToInterrupt(BOARD_TBOX_G03), isr_abajo, CHANGE);
    attachInterrupt(digitalPinToInterrupt(BOARD_TBOX_G04), isr_izq, CHANGE);
    attachInterrupt(digitalPinToInterrupt(BOARD_TBOX_G02), isr_der, CHANGE);

    static lv_indev_drv_t drv_tactil, drv_raton, drv_bola, drv_kb;

    lv_indev_drv_init(&drv_tactil);
    drv_tactil.type = LV_INDEV_TYPE_POINTER;
    drv_tactil.read_cb = leer_tactil;
    s_tactil_indev = lv_indev_drv_register(&drv_tactil);

    lv_indev_drv_init(&drv_raton);
    drv_raton.type = LV_INDEV_TYPE_POINTER;
    drv_raton.read_cb = leer_raton;
    s_raton = lv_indev_drv_register(&drv_raton);

    lv_indev_drv_init(&drv_bola);
    drv_bola.type = LV_INDEV_TYPE_KEYPAD;
    drv_bola.read_cb = leer_bola_navegacion;
    s_bola_kp = lv_indev_drv_register(&drv_bola);

    lv_indev_drv_init(&drv_kb);
    drv_kb.type = LV_INDEV_TYPE_KEYPAD;
    drv_kb.read_cb = leer_teclado;
    s_kb_indev = lv_indev_drv_register(&drv_kb);

    crear_cursor();
    entrada_set_modo_bola(ajustes_modo_bola());
}

void entrada_set_grupo(lv_group_t *g)
{
    s_grupo = g;
    if (s_kb_indev) lv_indev_set_group(s_kb_indev, g);
    if (s_bola_kp) lv_indev_set_group(s_bola_kp, g);
}

lv_group_t *entrada_grupo() { return s_grupo; }

// ---------------------------------------------------------------------------
// «Teclado y ratón» (V6)
// ---------------------------------------------------------------------------
struct EstadoHid {
    ColaTeclas cola;        // las teclas para el ordenador
    int32_t sim_dx, sim_dy; // (pruebas) movimiento de la bola de mentira
    int8_t sim_boton;       // (pruebas) -1 = la bola de verdad; 0/1 = suelta/pulsada
};

static void hid_meter(uint32_t k)
{
    if (s_eh) s_eh->cola.meter(k);
}

void entrada_set_hid(bool si)
{
    if (si == s_hid) return;
    s_cola_kb.vaciar();
    s_cola_bola.vaciar();
    s_acc_x = s_acc_y = 0;
    s_clics = 0;
    if (si) {
        EstadoHid *e = (EstadoHid *)mem_reservar(sizeof(EstadoHid));
        if (!e) return;   // (sin PSRAM no se enciende: la pantalla lo comprueba con entrada_hid())
        memset(e, 0, sizeof(EstadoHid));
        e->sim_boton = -1;
        s_eh = e;
        if (s_raton) lv_indev_enable(s_raton, false);   // la bola es del ordenador: sin flechita en el T-Deck
        if (s_cursor) lv_obj_add_flag(s_cursor, LV_OBJ_FLAG_HIDDEN);
    } else {
        EstadoHid *e = s_eh;
        s_eh = nullptr;
        mem_liberar(e);   // (se borra: la cola llevaba lo tecleado)
        // Si la bola sigue pulsada al salir, ese clic ya no cuenta (ni como clic ni como pulsación larga).
        if (s_btn_abajo) s_btn_largo = true;
        entrada_set_modo_bola(s_modo_bola);
    }
}

bool entrada_hid() { return s_hid; }

uint32_t entrada_hid_tomar_tecla() { return (s_eh && !s_eh->cola.vacia()) ? s_eh->cola.sacar() : 0; }

void entrada_hid_bola(int32_t *dx, int32_t *dy, bool *abajo)
{
    bola_sondear();
    *dx = s_acc_x;
    *dy = s_acc_y;
    *abajo = s_btn_abajo;
    s_acc_x = s_acc_y = 0;
    if (!s_eh) return;
    *dx += s_eh->sim_dx;
    *dy += s_eh->sim_dy;
    s_eh->sim_dx = s_eh->sim_dy = 0;
    if (s_eh->sim_boton >= 0) *abajo = s_eh->sim_boton == 1;
}

uint32_t entrada_prueba_tecla_hid(uint32_t k)
{
    if (!s_hid) return entrada_prueba_tecla(k);
    if (k == LV_KEY_ESC) pedir_accion(ACC_SALIR);
    else if (k != LV_KEY_NEXT && k != LV_KEY_PREV) hid_meter(k);
    actividad();
    return 0;
}

void entrada_prueba_bola(int32_t dx, int32_t dy, int8_t boton)
{
    if (!s_eh) return;
    s_eh->sim_dx += dx;
    s_eh->sim_dy += dy;
    s_eh->sim_boton = boton;
    if (dx || dy || boton >= 0) actividad();
}

bool entrada_prueba_gesto_atras_hid()
{
    // Lo mismo que decide leer_tactil con un deslizamiento de izquierda a derecha.
    Gesto g = gesto_en_curso(120, 0, 100, 0);
    if (g == GESTO_ATRAS && s_hid) g = GESTO_NADA;
    return g == GESTO_ATRAS;
}
