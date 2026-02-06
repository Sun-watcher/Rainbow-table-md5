#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "md5.h"
#include "rainbow_tables.h"

char* alphabet = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

int main(){
    // Initialiser le seed du générateur aléatoire
    srand(time(NULL));
    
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
    printf("\n\n");
    
    // Test de construction de rainbow table
    printf("=== Test Rainbow Table ===\n");
    printf("Génération d'une petite table arc-en-ciel...\n");
    
    const char* table_filename = "/tmp/rainbow_table_test.json";
    size_t table_size = 10;           // 10 chaînes
    size_t chain_length = 5;          // 5 itérations par chaîne
    size_t pwd_length = 4;            // Mots de passe de 4 caractères
    size_t hash_length = 16;          // MD5 = 16 bytes
    
    construct_rainbow_table(table_filename, table_size, chain_length, pwd_length, hash_length, alphabet);
    
    printf("Table arc-en-ciel écrite dans: %s\n", table_filename);
    printf("Paramètres:\n");
    printf("  - Taille: %zu chaînes\n", table_size);
    printf("  - Longueur de chaîne: %zu itérations\n", chain_length);
    printf("  - Longueur de mot de passe: %zu caractères\n", pwd_length);
    
    // Afficher un aperçu du fichier
    printf("\nAperçu du fichier JSON:\n");
    FILE* file = fopen(table_filename, "r");
    if (file) {
        char buffer[256];
        int count = 0;
        while (fgets(buffer, sizeof(buffer), file) && count < 5) {
            printf("%s", buffer);
            count++;
        }
        if (count >= 5) printf("...\n");
        fclose(file);
    }
    
    return 0;
}