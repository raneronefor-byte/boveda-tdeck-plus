// web_pagina.cpp — Ver web.h (web_archivo_pagina). La página solo se mete aquí: un único sitio en el programa
// para el servidor (web_esp.cpp) y para sus pruebas (autoprueba_web.cpp). Hay una página por idioma
// (web/generar_web.py): se da la del idioma de la Bóveda.
#include <string.h>
#include "textos.h"
#include "web.h"
#include "web_pagina.h"

const uint8_t *web_archivo_pagina(const char *ruta, size_t *n, const char **tipo)
{
    *n = 0;
    *tipo = nullptr;
    if (!ruta) return nullptr;
    if (!strcmp(ruta, "/") || !strcmp(ruta, "/index.html")) {
        bool en = idioma_actual() == IDIOMA_EN;
        *n = en ? WEB_INDEX_EN_N : WEB_INDEX_ES_N;
        *tipo = NO_T("text/html; charset=utf-8");
        return en ? WEB_INDEX_EN : WEB_INDEX_ES;
    }
    if (!strcmp(ruta, "/app.js")) {
        bool en = idioma_actual() == IDIOMA_EN;
        *n = en ? WEB_APP_EN_N : WEB_APP_ES_N;
        *tipo = NO_T("text/javascript; charset=utf-8");
        return en ? WEB_APP_EN : WEB_APP_ES;
    }
    if (!strcmp(ruta, "/estilo.css")) {
        *n = WEB_ESTILO_N;
        *tipo = NO_T("text/css; charset=utf-8");
        return WEB_ESTILO;
    }
    return nullptr;
}
