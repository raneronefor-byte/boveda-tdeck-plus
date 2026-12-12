// web_pagina.cpp — Ver web.h (web_archivo_pagina). La página solo se mete aquí: un único sitio en el programa
// para el servidor (web_esp.cpp) y para sus pruebas (autoprueba_web.cpp).
#include <string.h>
#include "web.h"
#include "web_pagina.h"

const uint8_t *web_archivo_pagina(const char *ruta, size_t *n, const char **tipo)
{
    *n = 0;
    *tipo = nullptr;
    if (!ruta) return nullptr;
    if (!strcmp(ruta, "/") || !strcmp(ruta, "/index.html")) {
        *n = WEB_INDEX_N;
        *tipo = "text/html; charset=utf-8";
        return WEB_INDEX;
    }
    if (!strcmp(ruta, "/app.js")) {
        *n = WEB_APP_N;
        *tipo = "text/javascript; charset=utf-8";
        return WEB_APP;
    }
    if (!strcmp(ruta, "/estilo.css")) {
        *n = WEB_ESTILO_N;
        *tipo = "text/css; charset=utf-8";
        return WEB_ESTILO;
    }
    return nullptr;
}
