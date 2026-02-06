#include "rainbow_tables.h"
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "md5.h"
#include <stdio.h>
#include <cJSON.h>
#include <omp.h>

void reduction(const char* hash, size_t hash_length, size_t index, char* output, size_t pwd_length, const char* alphabet) {
    size_t alphabet_length = strlen(alphabet);
    
    // Convertir le hash en nombre entier
    uint64_t hash_value = 0;
    size_t bytes_to_use = (hash_length < 8) ? hash_length : 8;
    
    for (size_t i = 0; i < bytes_to_use; i++) {
        hash_value = (hash_value << 8) | ((unsigned char)hash[i]);
    }
    
    // Si le hash est plus court que 8 bytes, décaler pour avoir une bonne distribution
    if (bytes_to_use < 8) {
        hash_value <<= (8 - bytes_to_use) * 8;
    }
    
    // Mélanger avec l'index pour varier la réduction
    hash_value ^= (uint64_t)index;
    
    // Générer le mot de passe de longueur pwd_length
    for (int i = pwd_length - 1; i >= 0; i--) {
        output[i] = alphabet[hash_value % alphabet_length];
        hash_value /= alphabet_length;
    }
    output[pwd_length] = '\0';
}

void generate_random_password(char* output, size_t pwd_length, const char* alphabet) {
    size_t alphabet_length = strlen(alphabet);
    for (size_t i = 0; i < pwd_length; i++) {
        output[i] = alphabet[rand() % alphabet_length];
    }
    output[pwd_length] = '\0';
}

TableEntry* create_table_entry(size_t pwd_length) {
    TableEntry* entry = malloc(sizeof(TableEntry));
    if (!entry) {
        perror("Erreur d'allocation mémoire pour TableEntry");
        return NULL;
    }
    
    entry->start_password = malloc(pwd_length + 1);
    entry->end_password = malloc(pwd_length + 1);
    entry->pwd_length = pwd_length;
    
    if (!entry->start_password || !entry->end_password) {
        perror("Erreur d'allocation mémoire pour les mots de passe");
        free(entry->start_password);
        free(entry->end_password);
        free(entry);
        return NULL;
    }
    
    return entry;
}

void load_rainbow_table(const char* table_filename, TableEntry** entries, size_t* table_size) {
    FILE* file = fopen(table_filename, "r");
    if (!file) {
        perror("Erreur lors de l'ouverture du fichier de la table arc-en-ciel");
        *entries = NULL;
        *table_size = 0;
        return;
    }
    
    // Lire tout le contenu du fichier
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char* file_content = malloc(file_size + 1);
    if (!file_content) {
        perror("Erreur d'allocation mémoire pour le contenu du fichier");
        fclose(file);
        *entries = NULL;
        *table_size = 0;
        return;
    }
    
    fread(file_content, 1, file_size, file);
    file_content[file_size] = '\0';
    fclose(file);
    
    // Parser en JSON
    cJSON* root = cJSON_Parse(file_content);
    free(file_content);
    
    if (!root) {
        perror("Erreur lors de l'analyse du JSON");
        *entries = NULL;
        *table_size = 0;
        return;
    }
    
    // Extraire les métadonnées et le tableau des entrées
    cJSON* metadata = cJSON_GetObjectItem(root, "metadata");
    if (!metadata) {
        perror("Métadonnées manquantes dans le JSON");
        cJSON_Delete(root);
        *entries = NULL;
        *table_size = 0;
        return;
    }
    
    cJSON* table_entry_array = cJSON_GetObjectItem(root, "table_entry");
    if (!table_entry_array) {
        perror("Tableau des entrées manquant dans le JSON");
        cJSON_Delete(root);
        *entries = NULL;
        *table_size = 0;
        return;
    }

    // Récupérer la taille de la table
    *table_size = cJSON_GetArraySize(table_entry_array);
    *entries = malloc(sizeof(TableEntry) * (*table_size));
    if (!*entries) {
        perror("Erreur d'allocation mémoire pour les entrées de la table");
        cJSON_Delete(root);
        *table_size = 0;
        return;
    }

    // Remplir les entrées
    for (size_t i = 0; i < *table_size; i++) {
        cJSON* entry_json = cJSON_GetArrayItem(table_entry_array, i);
        cJSON* start_json = cJSON_GetObjectItem(entry_json, "start");
        cJSON* end_json = cJSON_GetObjectItem(entry_json, "end");
        
        TableEntry* entry = create_table_entry(strlen(start_json->valuestring));
        if (!entry) {
            // Libérer les entrées déjà allouées en cas d'erreur
            for (size_t j = 0; j < i; j++) {
                free_table_entry(&(*entries)[j]);
            }
            free(*entries);
            cJSON_Delete(root);
            *entries = NULL;
            *table_size = 0;
            return;
        }
        
        strcpy(entry->start_password, start_json->valuestring);
        strcpy(entry->end_password, end_json->valuestring);
        (*entries)[i] = *entry;
        free(entry);
    }
}

void free_table_entry(TableEntry* entry) {
    if (entry) {
        free(entry->start_password);
        free(entry->end_password);
    }
}

void construct_rainbow_table(const char* table_filename, size_t table_size, size_t chain_length, size_t pwd_length, size_t hash_length, const char* alphabet) {
    // Créer l'objet JSON principal
    cJSON* root = cJSON_CreateObject();
    if (!root) {
        perror("Erreur lors de la création de l'objet JSON");
        return;
    }
    
    // Créer la section métadonnées
    cJSON* metadata = cJSON_CreateObject();
    cJSON_AddNumberToObject(metadata, "table_size", table_size);
    cJSON_AddNumberToObject(metadata, "chain_length", chain_length);
    cJSON_AddNumberToObject(metadata, "pwd_length", pwd_length);
    cJSON_AddNumberToObject(metadata, "hash_length", hash_length);
    cJSON_AddStringToObject(metadata, "hash_algorithm", "md5");
    cJSON_AddItemToObject(root, "metadata", metadata);
    
    // Créer le tableau table_entry
    cJSON* table_entry_array = cJSON_CreateArray();
    
    char* start_password = (char*)malloc(sizeof(char)*(pwd_length + 1));
    char* current_password = (char*)malloc(sizeof(char)*(pwd_length + 1));
    char* hash = (char*)malloc(sizeof(char)*(hash_length + 1));
    
    if (!start_password || !current_password) {
        perror("Erreur d'allocation mémoire");
        free(start_password);
        free(current_password);
        cJSON_Delete(root);
        return;
    }
    
    // Tableau temporaire pour stocker les chaînes avant ajout au JSON
    TableEntry* temp_entries = (TableEntry*)malloc(sizeof(TableEntry) * table_size);
    if (!temp_entries) {
        perror("Erreur d'allocation mémoire pour temp_entries");
        free(start_password);
        free(current_password);
        free(hash);
        cJSON_Delete(root);
        return;
    }
    
    // Génération parallélisée des chaînes
    #pragma omp parallel for private(start_password, current_password, hash) schedule(dynamic)
    for (size_t i = 0; i < table_size; i++) {
        char* local_start = (char*)malloc(sizeof(char)*(pwd_length + 1));
        char* local_current = (char*)malloc(sizeof(char)*(pwd_length + 1));
        char* local_hash = (char*)malloc(sizeof(char)*(hash_length + 1));
        
        // Générer un mot de passe de départ aléatoire
        generate_random_password(local_start, pwd_length, alphabet);
        strcpy(local_current, local_start);
        
        // Construire la chaîne
        for (size_t j = 0; j < chain_length; j++) {
            md5(local_current, local_hash);
            reduction(local_hash, hash_length, j, local_current, pwd_length, alphabet);
        }
        
        // Stocker dans le tableau temporaire
        temp_entries[i].start_password = (char*)malloc(pwd_length + 1);
        temp_entries[i].end_password = (char*)malloc(pwd_length + 1);
        strcpy(temp_entries[i].start_password, local_start);
        strcpy(temp_entries[i].end_password, local_current);
        temp_entries[i].pwd_length = pwd_length;
        
        free(local_start);
        free(local_current);
        free(local_hash);
    }
    
    // Ajouter au JSON (séquentiel, un seul thread)
    for (size_t i = 0; i < table_size; i++) {
        cJSON* entry = cJSON_CreateObject();
        cJSON_AddStringToObject(entry, "start", temp_entries[i].start_password);
        cJSON_AddStringToObject(entry, "end", temp_entries[i].end_password);
        cJSON_AddItemToArray(table_entry_array, entry);
    }
    
    cJSON_AddItemToObject(root, "table_entry", table_entry_array);
    
    // Libérer le tableau temporaire
    for (size_t i = 0; i < table_size; i++) {
        free(temp_entries[i].start_password);
        free(temp_entries[i].end_password);
    }
    free(temp_entries);
    free(start_password);
    free(current_password);
    free(hash);
    
    // Écrire le JSON dans le fichier
    FILE* file = fopen(table_filename, "w");
    if (!file) {
        perror("Erreur lors de l'ouverture du fichier de la table arc-en-ciel");
        cJSON_Delete(root);
        return;
    }
    
    char* json_string = cJSON_Print(root);
    if (json_string) {
        fprintf(file, "%s", json_string);
        free(json_string);
    }
    
    fclose(file);
    cJSON_Delete(root);
}

TableEntry* construct_rainbow_table_inmemory(size_t table_size, size_t chain_length, size_t pwd_length, size_t hash_length, const char* alphabet) {
    // Allouer la table directement en mémoire
    TableEntry* entries = (TableEntry*)malloc(sizeof(TableEntry) * table_size);
    if (!entries) {
        perror("Erreur d'allocation mémoire pour entries");
        return NULL;
    }
    
    // Variable statique pour tracker le dernier pourcentage affiché
    int last_percentage = -1;
    
    // Génération parallélisée des chaînes avec affichage de progression
    #pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < table_size; i++) {
        // Afficher la progression tous les 10%
        #pragma omp critical
        {
            int percentage = (int)((i * 100) / table_size);
            
            // Afficher seulement quand on franchit un multiple de 10
            if (percentage / 10 > last_percentage / 10) {
                printf("\r  Progression: %d%%", percentage);
                fflush(stdout);
                last_percentage = percentage;
            }
        }
        
        char* local_start = (char*)malloc(sizeof(char)*(pwd_length + 1));
        char* local_current = (char*)malloc(sizeof(char)*(pwd_length + 1));
        char* local_hash = (char*)malloc(sizeof(char)*(hash_length + 1));
        
        // Générer un mot de passe de départ aléatoire
        generate_random_password(local_start, pwd_length, alphabet);
        strcpy(local_current, local_start);
        
        // Construire la chaîne
        for (size_t j = 0; j < chain_length; j++) {
            md5(local_current, local_hash);
            reduction(local_hash, hash_length, j, local_current, pwd_length, alphabet);
        }
        
        // Stocker directement dans le tableau
        entries[i].start_password = (char*)malloc(pwd_length + 1);
        entries[i].end_password = (char*)malloc(pwd_length + 1);
        strcpy(entries[i].start_password, local_start);
        strcpy(entries[i].end_password, local_current);
        entries[i].pwd_length = pwd_length;
        
        free(local_start);
        free(local_current);
        free(local_hash);
    }
    
    printf("\r  Progression: 100%%\n");
    
    return entries;
}

void on_line_attack(const char* target_hash, TableEntry* rainbow_table, size_t table_size, size_t chain_length, size_t pwd_length, size_t hash_length, const char* alphabet, char* recovered_password) {
    char* output_hash = (char*)malloc(hash_length);
    char* reduced_password = (char*)malloc(pwd_length + 1); // +1 pour le caractère nul
    char* current_hash = (char*)malloc(hash_length);
    
    if (!output_hash || !reduced_password || !current_hash) {
        perror("Erreur d'allocation mémoire");
        free(output_hash);
        free(reduced_password);
        free(current_hash);
        return;
    }
    
    // Flag pour indiquer si le mot de passe a été trouvé
    int found = 0;
    size_t found_table_index = 0;
    int found_chain_position = 0;
    
    // Parcourir les positions possibles dans la chaîne
    for (int pos = (int)chain_length - 1; pos >= 0 && !found; pos--) {
        // Copier le hash cible 
        memcpy(current_hash, target_hash, hash_length);
        
        // Appliquer les réductions et hash successifs
        for (size_t i = (size_t)pos; i < chain_length; i++) {
            reduction(current_hash, hash_length, i, reduced_password, pwd_length, alphabet);
            md5(reduced_password, output_hash);
            memcpy(current_hash, output_hash, hash_length);
        }
        
        // Recherche parallélisée dans la table
        #pragma omp parallel for schedule(static) reduction(|:found)
        for (size_t j = 0; j < table_size; j++) {
            if (found) continue;  // Éviter les calculs inutiles si déjà trouvé
            
            // Match trouvé donc vérifier la chaîne
            if (strcmp(rainbow_table[j].end_password, reduced_password) == 0) { 
                // Recréer la chaîne depuis le mot de passe de départ
                char local_password[pwd_length + 1];
                char* local_hash = (char*)malloc(hash_length);
                strcpy(local_password, rainbow_table[j].start_password);
                
                for (size_t k = 0; k < chain_length; k++) {
                    md5(local_password, local_hash);

                    // Mot de passe trouvé
                    if (memcmp(local_hash, target_hash, hash_length) == 0) {
                        #pragma omp critical
                        {
                            if (!found) {
                                strcpy(recovered_password, local_password);
                                found = 1;
                                found_table_index = j;
                                found_chain_position = k;
                            }
                        }
                        break;
                    }
                    reduction(local_hash, hash_length, k, local_password, pwd_length, alphabet);
                }
                free(local_hash);
            }
        }
    }
    
    // Afficher les détails du résultat
    if (found) {
        printf("\n");
        printf("  ✓ Mot de passe trouvé !\n");
        printf("    - Mot de passe: %s\n", recovered_password);
        printf("    - Index table: %zu\n", found_table_index);
        printf("    - Position chaîne: %d\n", found_chain_position);
        
        // Afficher le hash trouvé en hexadécimal
        printf("    - Hash trouvé: ");
        for (size_t i = 0; i < hash_length; i++) {
            printf("%02x", (unsigned char)target_hash[i]);
        }
        printf("\n");
    } else {
        recovered_password[0] = '\0';
        printf("\n  ✗ Mot de passe non trouvé\n");
    }
    
    free(output_hash);
    free(reduced_password);
    free(current_hash);
}   