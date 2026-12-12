// storage.h — microSD (bus SPI compartido, protegido con el mutex de board.h).
// Montar la tarjeta y dar su estado. Los archivos de la bóveda (escritura atómica,
// copias, borrados solo en /carpeta_segura/) van con storage_seguro.h.
#pragma once
#include <stdint.h>

bool storage_iniciar();          // monta la SD (true si hay tarjeta)
bool storage_sd_lista();
uint32_t storage_sd_total_mb();  // tamaño de la tarjeta (MB)
uint32_t storage_sd_usado_mb();  // espacio usado (MB)
// Tamaño y espacio usado ahora mismo (Fase 5, estado del equipo). false sin tarjeta.
bool storage_sd_espacio(uint64_t *total, uint64_t *usado);
