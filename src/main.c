#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "md5.h"
#include "rainbow_tables.h"



void print_usage(const char* prog_name) {
    printf("Usage: %s [options]\n\n", prog_name);
    printf("Options:\n");
    printf("  --help                 Affiche cette aide\n");
    printf("  --tables SIZE          Nombre de chaînes (défaut: 100000)\n");
    printf("  --chains LENGTH        Nombre d'itérations par chaîne (défaut: 200)\n");
    printf("  --target PASSWORD      Mot de passe à attaquer (défaut: Hell)\n");
    printf("  --no-tests             Désactiver les tests détaillés\n");
    printf("  --quick                Mode rapide (tables réduites)\n\n");
    printf("Exemples:\n");
    printf("  %s                           # Configuration par défaut\n", prog_name);
    printf("  %s --quick --target test     # Mode rapide avec 'test'\n", prog_name);
    printf("  %s --tables 50000 --chains 100  # Configuration custom\n\n", prog_name);
}

double get_time_diff(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;
}

int main(int argc, char* argv[]){
    char* alphabet = "0123456789abcdef";

    // Paramètres par défauts
    size_t table_size = 500000;
    size_t chain_length = 5000;
    const char* target_password = "01fe23a";
    int run_tests = 1;
    unsigned char hash_output[16];
    md5(target_password, (char*)hash_output);
    
    // Parser les arguments de ligne de commande
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        else if (strcmp(argv[i], "--tables") == 0 && i + 1 < argc) {
            table_size = atoll(argv[++i]);
        }
        else if (strcmp(argv[i], "--chains") == 0 && i + 1 < argc) {
            chain_length = atoll(argv[++i]);
        }
        else if (strcmp(argv[i], "--target") == 0 && i + 1 < argc) {
            target_password = argv[++i];
        }
        else if (strcmp(argv[i], "--no-tests") == 0) {
            run_tests = 0;
        }
        else if (strcmp(argv[i], "--quick") == 0) {
            table_size = 10000;
            chain_length = 50;
        }
    }
    
    // Initialiser le seed du générateur aléatoire
    srand(time(NULL));
    
    const char* table_filename = "bin/rainbow_table_test.json";
    size_t pwd_length = strlen(target_password);
    size_t hash_length = 16;            // MD5 = 16 bytes
    
    // Variables de temps
    struct timespec time_start, time_end;
    
    // Afficher les paramètres
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║        SYSTÈME RAINBOW TABLE - DÉMONSTRATION               ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n\n");
    
    printf("📋 Paramètres de configuration:\n");
    printf("  • Nombre de chaînes:        %zu\n", table_size);
    printf("  • Itérations par chaîne:    %zu\n", chain_length);
    printf("  • Longueur de mot de passe: %zu caractères\n", pwd_length);
    printf("  • Type de hash:             MD5 (16 bytes)\n");
    printf("  • Alphabet:                 %zu caractères \n", strlen(alphabet));
    printf("  • Mot de passe cible:       '%s'\n", target_password);
    printf("  • Hashage cible (MD5):      ");
    for (int i = 0; i < 16; i++) {
        printf("%02x", hash_output[i]);
    }
    printf("\n");
    #ifdef USE_OPENMP
    printf("  • Parallélisation:          OpenMP ACTIVÉE\n");
    #else
    printf("  • Parallélisation:          DÉSACTIVÉE\n");
    #endif
    printf("\n");

    // Étape 1: Construire la table directement en mémoire
    printf("=== Génération Rainbow Table ===\n");
    printf("⏱️  Génération en cours...\n");
    
    clock_gettime(CLOCK_MONOTONIC, &time_start);
    TableEntry* loaded_entries = construct_rainbow_table_inmemory(table_size, chain_length, pwd_length, hash_length, alphabet);
    size_t loaded_table_size = table_size;
    clock_gettime(CLOCK_MONOTONIC, &time_end);
    
    double time_construct = get_time_diff(time_start, time_end);
    
    printf("✓ Table générée en mémoire\n");
    printf("⏱️  Temps: %.3f secondes\n\n", time_construct);
    
    // Étape 2: Attaque
    printf("=== Attaque Online ===\n");

    
    char recovered_password[pwd_length + 1];
    printf("⏱️  Attaque sur le mot de passe '%s' en cours...\n", target_password);
    
    clock_gettime(CLOCK_MONOTONIC, &time_start);
    on_line_attack((const char*)hash_output, loaded_entries, loaded_table_size, chain_length, pwd_length, hash_length, alphabet, recovered_password);
    clock_gettime(CLOCK_MONOTONIC, &time_end);
    
    double time_attack = get_time_diff(time_start, time_end);
    
    
    printf("\n╔═══════════════════════════════════════════╗\n");
    printf("║          RÉSUMÉ DE L'EXÉCUTION          ║\n");
    printf("╠═══════════════════════════════════════════╣\n");
    printf("║ Génération: %10.3f secondes          ║\n", time_construct);
    printf("║ Attaque:    %10.3f secondes          ║\n", time_attack);
    printf("║ Total:      %10.3f secondes          ║\n", time_construct + time_attack);
    printf("║ Résultat:   %s ║\n", 
           (strlen(recovered_password) > 0 && strcmp(recovered_password, target_password) == 0) ? "✓ RÉUSSI" : "✗ ÉCHOUÉ");
    printf("╚═══════════════════════════════════════════╝\n");
    
    if (strlen(recovered_password) > 0 && strcmp(recovered_password, target_password) == 0) {
        printf("\n🔓 Mot de passe récupéré: '%s'\n", recovered_password);
    }
    
    // Nettoyage
    for (size_t i = 0; i < loaded_table_size; i++) {
        free_table_entry(&loaded_entries[i]);
    }
    free(loaded_entries);
    
    return 0;
}