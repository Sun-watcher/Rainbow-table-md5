#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "md5.h"
#include "rainbow_tables.h"

char* alphabet = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

int main(){
    
    const char* table_filename = "bin/rainbow_table_test.json";
    size_t table_size = 10;           // 10 chaînes
    size_t chain_length = 5;          // 5 itérations par chaîne
    size_t pwd_length = 4;            // Mots de passe de 4 caractères
    size_t hash_length = 16;          // MD5 = 16 bytes

    // Test de chargement de la rainbow table
    printf("\n=== Test Chargement Rainbow Table ===\n");
    printf("Chargement de la table depuis: %s\n", table_filename);
    
    TableEntry* loaded_entries = NULL;
    size_t loaded_table_size = 0;
    
    load_rainbow_table(table_filename, &loaded_entries, &loaded_table_size);
    
    printf("Table chargée avec succès!\n");
    printf("Nombre d'entrées chargées: %zu\n", loaded_table_size);
    
    // Afficher quelques entrées
    printf("\nPremières entrées chargées:\n");
    for (size_t i = 0; i < (loaded_table_size < 3 ? loaded_table_size : 3); i++) {
        printf("  [%zu] start: %s -> end: %s\n", 
               i, loaded_entries[i].start_password, loaded_entries[i].end_password);
    }
    
    // Libérer la mémoire
    for (size_t i = 0; i < loaded_table_size; i++) {
        free_table_entry(&loaded_entries[i]);
    }
    free(loaded_entries);
    
    return 0;
}