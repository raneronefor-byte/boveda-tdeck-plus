// csv_import.cpp — Ver csv_import.h.
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include "crypto.h"
#include "csv_import.h"
#include "memoria.h"
#include "utf8.h"

// --- Lector de CSV ---------------------------------------------------------------------------------
LectorCsv::LectorCsv(const char *s, size_t n) : s_(s), len_(s ? n : 0)
{
    // Marca BOM (EF BB BF) del principio: no es parte del primer nombre de columna.
    if (len_ >= 3 && (uint8_t)s_[0] == 0xEF && (uint8_t)s_[1] == 0xBB && (uint8_t)s_[2] == 0xBF) pos_ = 3;
    // Una fila nunca tiene más letras que todo el archivo; + el 0 final de cada campo.
    cap_ = len_ + CSV_MAX_CAMPOS + 1;
    buf_ = (char *)mem_reservar(cap_);
}

LectorCsv::~LectorCsv() { mem_liberar(buf_); }   // (se borra al soltarlo: lleva contraseñas)

const char *LectorCsv::campo(size_t i) const { return (buf_ && i < n_) ? buf_ + ini_[i] : ""; }

bool LectorCsv::fila()
{
    for (;;) {
        n_ = 0;
        if (!buf_ || roto_ || pos_ >= len_) return false;
        size_t w = 0, total = 0;
        bool fin = false;
        while (!fin) {
            size_t ini = w;
            bool guardar = total < CSV_MAX_CAMPOS;
            if (s_[pos_] == '"') {   // campo entre comillas: comas y saltos de línea son texto
                pos_++;
                for (;;) {
                    if (pos_ >= len_) {   // comillas sin cerrar: el archivo está cortado
                        roto_ = true;
                        n_ = 0;
                        return false;
                    }
                    char c = s_[pos_++];
                    if (c == '"') {
                        if (pos_ < len_ && s_[pos_] == '"') {   // "" = una comilla
                            pos_++;
                            if (guardar) buf_[w++] = '"';
                        } else {
                            break;
                        }
                    } else if (guardar) {
                        buf_[w++] = c;
                    }
                }
            }
            // Sin comillas (o lo que quede tras cerrarlas): hasta la coma o el final de la línea.
            while (pos_ < len_ && s_[pos_] != ',' && s_[pos_] != '\n' && s_[pos_] != '\r') {
                if (guardar) buf_[w++] = s_[pos_];
                pos_++;
            }
            if (guardar) {
                buf_[w++] = 0;
                ini_[n_++] = ini;
            }
            total++;
            if (pos_ >= len_) {
                fin = true;
            } else if (s_[pos_] == ',') {
                pos_++;
                if (pos_ >= len_) {   // "a,b," al final del archivo: el último campo está vacío
                    if (total < CSV_MAX_CAMPOS) {
                        buf_[w] = 0;
                        ini_[n_++] = w++;
                    }
                    fin = true;
                }
            } else {   // final de línea: \r\n, \n o \r
                if (s_[pos_] == '\r' && pos_ + 1 < len_ && s_[pos_ + 1] == '\n') pos_ += 2;
                else pos_++;
                fin = true;
            }
        }
        for (size_t i = 0; i < n_; i++) utf8_sanear(buf_ + ini_[i]);
        if (n_ == 1 && buf_[ini_[0]] == 0) continue;   // línea en blanco
        return true;
    }
}

// --- Importar ----------------------------------------------------------------------------------------
namespace {
struct HuellaEnt {
    uint32_t h;   // FNV-1a de "sitio \x01 usuario plegado"
    uint32_t i;   // índice en bd.entradas
};

// Memoria de trabajo (en la PSRAM y se borra al soltarla: lleva usuarios).
struct Trabajo {
    char sitio[BD_SITIO_MAX], sitio2[BD_SITIO_MAX];
    char usu[BD_MAX_USUARIO * 4 + 1], usu2[BD_MAX_USUARIO * 4 + 1];
    char cab[32];
};

uint32_t fnv(const char *a, const char *b)
{
    uint32_t h = 2166136261u;
    for (const char *p = a; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    h = (h ^ 1u) * 16777619u;
    for (const char *p = b; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    return h;
}

// Nombre de columna: sin espacios alrededor y en minúsculas (solo ASCII: los de Google lo son).
void nombre_columna(const char *s, char *out, size_t n)
{
    while (*s == ' ' || *s == '\t') s++;
    size_t k = 0;
    for (; *s && k + 1 < n; s++) out[k++] = (*s >= 'A' && *s <= 'Z') ? (char)(*s - 'A' + 'a') : *s;
    while (k && (out[k - 1] == ' ' || out[k - 1] == '\t')) k--;
    out[k] = 0;
}

// Copia sin espacios alrededor (la web).
const char *recortar(const char *s, char *out, size_t n)
{
    while (*s == ' ' || *s == '\t') s++;
    size_t k = strlen(s);
    while (k && (s[k - 1] == ' ' || s[k - 1] == '\t')) k--;
    if (k >= n) k = n - 1;
    // (sin cortar un carácter por la mitad: utf8_sanear lo arregla si hiciera falta)
    memcpy(out, s, k);
    out[k] = 0;
    utf8_sanear(out);
    return out;
}

void avisar(VectorSeguro<AvisoCsv> *avisos, bool larga, const char *web, const char *usuario)
{
    if (!avisos || avisos->size() >= CSV_MAX_AVISOS) return;
    AvisoCsv a;
    a.larga = larga;
    if (!a.web.poner(web, BD_MAX_WEB) || !a.usuario.poner(usuario, BD_MAX_USUARIO)) return;   // (sin memoria: sin aviso)
    avisos->push_back(std::move(a));
}
}   // namespace

void csv_deshacer(BaseDatos &bd, size_t n_antes, uint32_t siguiente_antes)
{
    while (bd.entradas.size() > n_antes) bd.entradas.pop_back();   // (cada Texto se borra al destruirse)
    bd.siguiente = siguiente_antes;
}

bool csv_importar(BaseDatos &bd, const char *csv, size_t n, uint32_t ahora_unix, ResumenCsv *r,
                  VectorSeguro<AvisoCsv> *avisos)
{
    memset(r, 0, sizeof(*r));
    if (avisos) avisos->clear();
    LectorCsv l(csv, n);
    Trabajo *t = (Trabajo *)mem_reservar(sizeof(Trabajo));
    if (!l.memoria() || !t) {
        mem_liberar(t);
        return false;
    }
    // 1) Cabecera: name,url,username,password[,note] en cualquier orden.
    int c_nom = -1, c_url = -1, c_usu = -1, c_cla = -1, c_not = -1;
    if (l.fila()) {
        for (size_t i = 0; i < l.campos(); i++) {
            nombre_columna(l.campo(i), t->cab, sizeof(t->cab));
            int *c = !strcmp(t->cab, "name") ? &c_nom
                     : !strcmp(t->cab, "url") ? &c_url
                     : !strcmp(t->cab, "username") ? &c_usu
                     : !strcmp(t->cab, "password") ? &c_cla
                     : (!strcmp(t->cab, "note") || !strcmp(t->cab, "notes")) ? &c_not
                                                                              : nullptr;
            if (c && *c < 0) *c = (int)i;
        }
    }
    r->roto = l.roto();
    r->es_google = !r->roto && c_url >= 0 && c_usu >= 0 && c_cla >= 0;
    if (!r->es_google) {
        mem_liberar(t);
        return true;
    }
    const size_t n_antes = bd.entradas.size();
    const uint32_t sig_antes = bd.siguiente;

    // 2) Huellas de lo que ya hay (para no repetir sin recorrer toda la lista en cada fila).
    size_t lineas = 1;
    for (size_t i = 0; i < n; i++) lineas += csv[i] == '\n';
    size_t caben = BD_MAX_ENTRADAS > n_antes ? BD_MAX_ENTRADAS - n_antes : 0;
    VectorSeguro<HuellaEnt> viejas, nuevas;
    viejas.reserve(n_antes);
    nuevas.reserve(std::min(lineas, caben));
    bd.entradas.reserve(n_antes + std::min(lineas, caben));
    for (size_t i = 0; i < n_antes; i++) {
        bd_sitio(bd.entradas[i].web.c(), t->sitio, sizeof(t->sitio));
        bd_plegar(bd.entradas[i].usuario.c(), t->usu, sizeof(t->usu));
        viejas.push_back({fnv(t->sitio, t->usu), (uint32_t)i});
    }
    std::sort(viejas.begin(), viejas.end(), [](const HuellaEnt &a, const HuellaEnt &b) { return a.h < b.h; });

    // 3) Las filas.
    char web[BD_MAX_WEB * 4 + 1];
    bool ok = true;
    while (ok && l.fila()) {
        r->filas++;
        const char *url = recortar(l.campo(c_url), web, sizeof(web));
        const char *nom = c_nom >= 0 ? l.campo(c_nom) : "";
        const char *usu = l.campo(c_usu), *cla = l.campo(c_cla), *nota = c_not >= 0 ? l.campo(c_not) : "";
        const char *w = url[0] ? url : nom;   // (sin url: el nombre, como en el editor)
        if (!w[0] || (!usu[0] && !cla[0])) {
            r->vacias++;
            continue;
        }
        // Una contraseña, un usuario o una nota no se recortan nunca: esa fila no se añade.
        if (utf8_longitud(usu) > BD_MAX_USUARIO || utf8_longitud(cla) > BD_MAX_CLAVE ||
            utf8_longitud(nota) > BD_MAX_NOTA_CLAVE) {
            r->largas++;
            avisar(avisos, true, w, usu);
            continue;
        }
        bd_sitio(w, t->sitio, sizeof(t->sitio));
        bd_plegar(usu, t->usu, sizeof(t->usu));
        uint32_t h = fnv(t->sitio, t->usu);
        int ya = -1;
        auto rango = std::equal_range(viejas.begin(), viejas.end(), HuellaEnt{h, 0},
                                      [](const HuellaEnt &a, const HuellaEnt &b) { return a.h < b.h; });
        auto mismo = [&](uint32_t i) {
            const Entrada &e = bd.entradas[i];
            bd_sitio(e.web.c(), t->sitio2, sizeof(t->sitio2));
            bd_plegar(e.usuario.c(), t->usu2, sizeof(t->usu2));
            return !strcmp(t->sitio, t->sitio2) && !strcmp(t->usu, t->usu2);
        };
        for (auto it = rango.first; it != rango.second && ya < 0; ++it)
            if (mismo(it->i)) ya = (int)it->i;
        for (size_t k = 0; k < nuevas.size() && ya < 0; k++)
            if (nuevas[k].h == h && mismo(nuevas[k].i)) ya = (int)nuevas[k].i;
        if (ya >= 0) {
            const char *vieja = bd.entradas[ya].clave.c();
            size_t lv = strlen(vieja), lc = strlen(cla);
            if (lv == lc && cripto_iguales(vieja, cla, lc)) {
                r->repetidas++;
            } else {
                r->distintas++;
                avisar(avisos, false, w, usu);
            }
            continue;
        }
        if (bd.entradas.size() >= BD_MAX_ENTRADAS) {
            r->sin_sitio++;
            continue;
        }
        Entrada e;
        e.id = bd.nuevo_id();
        e.mod = ahora_unix;
        e.origen = ORIGEN_GOOGLE;   // grupo «Google (CSV)»
        // El nombre de Google suele ser la propia web: solo se guarda si dice algo más.
        bool nombre_util = nom[0] && strcmp(nom, w) != 0 && strcmp(nom, t->sitio) != 0;
        if (!e.web.poner(w, BD_MAX_WEB) || !e.usuario.poner(usu, BD_MAX_USUARIO) || !e.clave.poner(cla, BD_MAX_CLAVE) ||
            !e.nombre.poner(nombre_util ? nom : "", BD_MAX_NOMBRE) || !e.nota.poner(nota, BD_MAX_NOTA_CLAVE)) {
            ok = false;
            break;
        }
        nuevas.push_back({h, (uint32_t)bd.entradas.size()});
        bd.entradas.push_back(std::move(e));
        r->nuevas++;
    }
    cripto_borrar(web, sizeof(web));
    mem_liberar(t);
    if (!ok || l.roto()) {   // sin memoria o archivo cortado: nada a medias
        csv_deshacer(bd, n_antes, sig_antes);
        if (avisos) avisos->clear();
        bool roto = l.roto();
        memset(r, 0, sizeof(*r));
        r->es_google = true;
        r->roto = roto;
        return ok;
    }
    return true;
}
