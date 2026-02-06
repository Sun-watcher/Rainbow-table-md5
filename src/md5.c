#include "md5.h"
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

uint32_t leftrotate(uint32_t value, uint32_t amount) {
    value = (value << amount) | (value >> (32 - amount));
    return value;
}

void md5(const char* input, char* output) {
    uint32_t r[64] = {
        7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
        5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
        4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
        6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
    };

    uint32_t k[64] = {
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee,
        0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
        0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be,
        0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
        0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
        0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
        0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed,
        0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
        0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c,
        0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
        0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05,
        0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
        0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039,
        0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
        0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
        0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
    };

    // Préparation de l'état initial
    uint32_t h0 = 0x67452301;
    uint32_t h1 = 0xefcdab89;
    uint32_t h2 = 0x98badcfe;
    uint32_t h3 = 0x10325476;

    // Padding - utiliser un buffer séparé
    char padded[512];
    strcpy(padded, input);
    size_t initial_len = strlen(input);

    // Calcul de la nouvelle longueur avec padding
    size_t new_len = initial_len + 1;
    while (new_len % 64 != 56) {
        new_len++;
    }

    // Ajouter le bit "1"
    padded[initial_len] = 0x80; 

    // Append '0' bits
    for (size_t i = initial_len + 1; i < new_len; i++) {
        padded[i] = 0; 
    }

    // Append la longueur initiale en bits
    uint64_t bits_len = initial_len * 8;
    memcpy(padded + new_len, &bits_len, 8);
    new_len += 8;

    // Découpage en blocs de 512 bits
    size_t num_blocks = new_len / 64;
    for(size_t i = 0; i < num_blocks; i++) {
        uint32_t w[16];
        for(int j = 0; j < 16; j++) {
            w[j] = ((uint32_t)(uint8_t)padded[i * 64 + j * 4]) |
                   (((uint32_t)(uint8_t)padded[i * 64 + j * 4 + 1]) << 8) |
                   (((uint32_t)(uint8_t)padded[i * 64 + j * 4 + 2]) << 16) |
                   (((uint32_t)(uint8_t)padded[i * 64 + j * 4 + 3]) << 24);
        }

        // Initialisation des variables pour ce bloc
        uint32_t a = h0;
        uint32_t b = h1;
        uint32_t c = h2;
        uint32_t d = h3;

        // Main loop 
        for(int j = 0; j < 64; j++) {
            uint32_t f, g;
            if (j < 16) {
                f = (b & c) | ((~b) & d);
                g = j;
            } else if (j < 32) {
                f = (d & b) | ((~d) & c);
                g = (5 * j + 1) % 16;
            } else if (j < 48) {
                f = b ^ c ^ d;
                g = (3 * j + 5) % 16;
            } else {
                f = c ^ (b | (~d));
                g = (7 * j) % 16;
            }

            uint32_t temp = a;
            a = d;
            d = c;
            c = b;
            b = b + leftrotate((temp + f + k[j] + w[g]), r[j]);
        }

        // Ajout du hash de ce bloc à l'état global
        h0 += a;
        h1 += b;
        h2 += c;
        h3 += d;
    }

    // Stockage du résultat final dans output
    memcpy(output, &h0, 4);
    memcpy(output + 4, &h1, 4);
    memcpy(output + 8, &h2, 4);
    memcpy(output + 12, &h3, 4);
}

// Fonction pour tronquer un hash MD5 en bits
void truncate(const char* hash, char* output, size_t length_bits) {
    // Limiter à 128 bits (16 bytes) maximum
    if (length_bits > 128) {
        length_bits = 128;
    }
    
    // Calculer le nombre de bytes complets et les bits restants
    size_t full_bytes = length_bits / 8;
    size_t remaining_bits = length_bits % 8;
    
    // Copier les bytes complets
    if (full_bytes > 0) {
        memcpy(output, hash, full_bytes);
    }
    
    // Traiter les bits restants (masquer les bits inutiles du dernier byte)
    if (remaining_bits > 0) {
        unsigned char mask = (0xFF << (8 - remaining_bits)) & 0xFF;
        output[full_bytes] = ((unsigned char)hash[full_bytes]) & mask;
    }
}