#include <stdio.h>
#include "md5.h"

int main(){
    const char* input = "test";
    unsigned char output[16];
    unsigned char truncated[16];
    
    md5(input, (char*)output);
    
    // Afficher le hash complet en hexadécimal
    printf("MD5 complet (128 bits): ");
    for(int i = 0; i < 16; i++) {
        printf("%02x", output[i]);
    }
    printf("\n");
    
    // Tronquer à 32 bits et afficher
    truncate((char*)output, (char*)truncated, 32);
    printf("MD5 tronqué (32 bits): ");
    for(int i = 0; i < 4; i++) {
        printf("%02x", truncated[i]);
    }
    printf("\n");
    
    // Tronquer à 64 bits et afficher
    truncate((char*)output, (char*)truncated, 64);
    printf("MD5 tronqué (64 bits): ");
    for(int i = 0; i < 8; i++) {
        printf("%02x", truncated[i]);
    }
    printf("\n");
    
    return 0;
}