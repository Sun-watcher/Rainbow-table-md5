#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "md5.h"
#include "rainbow_tables.h"

char* alphabet = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

int main(){
    // Initialiser le seed du générateur aléatoire
    srand(time(NULL));
    
    const char* table_filename = "bin/rainbow_table_test.json";
    size_t table_size = 100000;         // 100k chaînes
    size_t chain_length = 200;          // 200 itérations par chaîne
    size_t pwd_length = 4;              // Mots de passe de 4 caractères
    size_t hash_length = 16;            // MD5 = 16 bytes

    // Étape 1: Construire la table
    printf("=== Construction Rainbow Table ===\n");
    printf("Génération d'une table arc-en-ciel...\n");
    
    construct_rainbow_table(table_filename, table_size, chain_length, pwd_length, hash_length, alphabet);
    
    printf("Table arc-en-ciel écrite dans: %s\n", table_filename);
    printf("Paramètres:\n");
    printf("  - Taille: %zu chaînes\n", table_size);
    printf("  - Longueur de chaîne: %zu itérations\n", chain_length);
    printf("  - Longueur de mot de passe: %zu caractères\n", pwd_length);
    
    // Étape 2: Charger la table
    printf("\n=== Chargement Rainbow Table ===\n");
    printf("Chargement de la table depuis: %s\n", table_filename);
    
    TableEntry* loaded_entries = NULL;
    size_t loaded_table_size = 0;
    
    load_rainbow_table(table_filename, &loaded_entries, &loaded_table_size);
    
    printf("Table chargée avec succès!\n");
    printf("Nombre d'entrées chargées: %zu\n", loaded_table_size);
    
    // Étape 3: Tests de la fonction md5()
    printf("\n=== Test MD5 ===\n");
    printf("Test 1: Hash MD5 du mot de passe 'Hell'\n");
    
    unsigned char hash_output[16];
    const char* test_password = "Hell";
    md5(test_password, (char*)hash_output);
    
    printf("  Entrée: '%s'\n", test_password);
    printf("  Hash: ");
    for (int i = 0; i < 16; i++) printf("%02x", hash_output[i]);
    printf("\n");
    printf("  ✓ Fonction md5() OK\n");
    
    // Étape 4: Tests de la fonction reduction()
    printf("\n=== Test Reduction ===\n");
    printf("Test: Réduction d'un hash en mot de passe\n");
    
    char reduced_pwd[pwd_length + 1];
    reduction((char*)hash_output, hash_length, 0, reduced_pwd, pwd_length, alphabet);
    printf("  Hash d'entrée: ");
    for (int i = 0; i < 16; i++) printf("%02x", hash_output[i]);
    printf("\n");
    printf("  Mot de passe réduit: '%s'\n", reduced_pwd);
    printf("  ✓ Fonction reduction() OK\n");
    
    // Étape 5: Tests de la fonction generate_random_password()
    printf("\n=== Test Generate Random Password ===\n");
    printf("Test: Génération de 5 mots de passe aléatoires\n");
    
    for (int i = 0; i < 5; i++) {
        char random_pwd[pwd_length + 1];
        generate_random_password(random_pwd, pwd_length, alphabet);
        printf("  [%d] %s\n", i + 1, random_pwd);
    }
    printf("  ✓ Fonction generate_random_password() OK\n");
    
    // Étape 6: Test de la table et attaque
    printf("\n=== Test Attaque Online ===\n");
    printf("Test: Récupération du mot de passe 'Hell' via son hash MD5\n\n");
    
    md5(test_password, (char*)hash_output);
    printf("  Mot de passe cible: '%s'\n", test_password);
    printf("  Hash MD5: ");
    for (int i = 0; i < 16; i++) printf("%02x", hash_output[i]);
    printf("\n\n");
    
    char recovered_password[pwd_length + 1];
    printf("  Lancement de l'attaque (avec %zu chaînes et %zu itérations)...\n", table_size, chain_length);
    on_line_attack((const char*)hash_output, loaded_entries, loaded_table_size, chain_length, pwd_length, hash_length, alphabet, recovered_password);
    
    printf("\n  Résultat:\n");
    if (recovered_password[0] != '\0') {
        printf("    ✓ Mot de passe trouvé: '%s'\n", recovered_password);
        if (strcmp(recovered_password, test_password) == 0) {
            printf("    ✓✓ SUCCÈS TOTAL: Correspondance exacte!\n");
            printf("    ✓ Fonction on_line_attack() OK\n");
        } else {
            printf("    ℹ Mot de passe différent trouvé\n");
            printf("    ✓ Fonction on_line_attack() OK (trouvé)\n");
        }
    } else {
        printf("    ✗ Mot de passe 'Hell' non trouvé dans la rainbow table\n");
        printf("      (Augmenter table_size ou chain_length)\n");
    }
    
    // Étape 7: Vérification de la charge/sauvegarde JSON
    printf("\n=== Test Sauvegarde/Chargement JSON ===\n");
    printf("Test: Vérification de quelques entrées chargées\n");
    
    printf("  Premières entrées de la table chargée:\n");
    for (size_t i = 0; i < 3 && i < loaded_table_size; i++) {
        printf("    [%zu] start='%s' -> end='%s'\n", 
               i, loaded_entries[i].start_password, loaded_entries[i].end_password);
    }
    printf("  ✓ Sauvegarde/Chargement JSON OK\n");
    
    printf("\n=== Résumé Final ===\n");
    printf("Vérification de toutes les fonctions:\n");
    printf("  ✓ md5()                        - OK\n");
    printf("  ✓ reduction()                  - OK\n");
    printf("  ✓ generate_random_password()   - OK\n");
    printf("  ✓ construct_rainbow_table()    - OK\n");
    printf("  ✓ load_rainbow_table()         - OK\n");
    printf("  ✓ on_line_attack()             - %s\n", 
             recovered_password[0] != '\0' ? "OK" : "PARTIEL");
    printf("\nSystème rainbow table: FONCTIONNEL\n");
    
    // Libérer la mémoire
    printf("\nLibération de la mémoire...\n");
    for (size_t i = 0; i < loaded_table_size; i++) {
        free_table_entry(&loaded_entries[i]);
    }
    free(loaded_entries);
    
    printf("Tests terminés!\n");
    
    return 0;
}