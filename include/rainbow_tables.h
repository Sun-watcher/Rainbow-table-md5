#ifndef _RAINBOW_TABLES_H_
#define _RAINBOW_TABLES_H_

#include <stdint.h>
#include <stddef.h>

// Structure pour stocker les extrémités d'une chaîne
typedef struct {
    char* start_password;   // Mot de passe de départ
    char* end_password;     // Mot de passe final
    size_t pwd_length;      // Longueur des mots de passe
} TableEntry;

void reduction(const char* hash, size_t hash_length, size_t index, char* output, size_t pwd_length, const char* alphabet);
void generate_random_password(char* output, size_t pwd_length, const char* alphabet);

TableEntry* create_table_entry(size_t pwd_length);
void load_rainbow_table(const char* table_filename, TableEntry** entries, size_t* table_size);
TableEntry* construct_rainbow_table_inmemory(size_t table_size, size_t chain_length, size_t pwd_length, size_t hash_length, const char* alphabet);

void free_table_entry(TableEntry* entry);

void construct_rainbow_table(const char* table_filename, size_t table_size, size_t chain_length, size_t pwd_length, size_t hash_length, const char* alphabet);

void on_line_attack(const char* target_hash, TableEntry* rainbow_table, size_t table_size, size_t chain_length, size_t pwd_length, size_t hash_length, const char* alphabet, char* recovered_password);

#endif // _RAINBOW_TABLES_H_