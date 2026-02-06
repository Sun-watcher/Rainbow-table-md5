#ifndef _MD5_H_
#define _MD5_H_

#include <stdint.h>
#include <stddef.h>

uint32_t leftrotate(uint32_t value, uint32_t amount);
void md5(const char* input, char* output);
void truncate(const char* hash, char* output, size_t length_bits);

#endif // _MD5_H_