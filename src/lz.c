#include <stdlib.h>
#include <string.h>
#include "lz.h"
#include "debug.h"

#define WINDOW_SIZE 32768 // Allowed reference of previous strings (allowed to span previous blocks)
#define MAX_MATCH   258   // Max range of matches 3.2.5 (max(3-258) => max(0-255))
#define MIN_MATCH   3

#define HASH_BITS 15
#define HASH_SIZE (1 << HASH_BITS)
#define HASH_MASK (HASH_SIZE - 1)

// Hash function for 3-byte sequences
static inline unsigned int hash3(const unsigned char* data) {
    return ((unsigned int)data[0] ^ 
            ((unsigned int)data[1] << 4) ^ 
            ((unsigned int)data[2] << 8)) & HASH_MASK;
}

/**
 * Find longest match using hash chain.
 * @param data: data stream
 * @param pos: current position
 * @param len: total length of data
 * @param head: hash table heads (-1 = no entry)
 * @param prev: hash chain links
 * @param out_offset: output offset of best match
 * @return Length of best match found (0 if none >= MIN_MATCH)
 */
static int find_match_hash(const unsigned char* data, size_t pos, size_t len,
                           int* head, int* prev, size_t* out_offset) {
    if (pos + MIN_MATCH > len) {
        *out_offset = 0;
        return 0;
    }
    
    unsigned int h = hash3(data + pos);
    int best_len = MIN_MATCH - 1;  // Need at least MIN_MATCH to accept
    size_t best_offset = 0;
    size_t max_len = len - pos;
    if (max_len > MAX_MATCH) max_len = MAX_MATCH;
    
    // Limit chain length to avoid worst-case O(n) per position
    int max_chain = 256;
    int match_pos = head[h];
    
    while (match_pos >= 0 && max_chain-- > 0) {
        size_t ref = (size_t)match_pos;
        size_t dist = pos - ref;
        
        // Check if within window
        if (dist > WINDOW_SIZE) break;
        
        // Quick check: compare last byte of current best first (speeds up rejection)
        if (best_len >= MIN_MATCH && data[ref + best_len] != data[pos + best_len]) {
            match_pos = prev[match_pos & (WINDOW_SIZE - 1)];
            if (match_pos >= (int)ref) break;  // Prevent infinite loop
            continue;
        }
        
        // Full comparison from start
        if (data[ref] == data[pos] && data[ref + 1] == data[pos + 1] && data[ref + 2] == data[pos + 2]) {
            int match_len = MIN_MATCH;
            while (match_len < (int)max_len && data[ref + match_len] == data[pos + match_len])
                match_len++;
            
            if (match_len > best_len) {
                best_len = match_len;
                best_offset = dist;
                
                // Early exit for max length match
                if (best_len >= (int)max_len) break;
            }
        }
        
        // Follow hash chain
        int next_pos = prev[match_pos & (WINDOW_SIZE - 1)];
        if (next_pos >= match_pos) break;  // Prevent infinite loop
        match_pos = next_pos;
    }
    
    *out_offset = best_offset;
    return best_len >= MIN_MATCH ? best_len : 0;
}

/**
 * @param: data: stream of data 
 * @param: len: length of the data
 * @param num_tokens: the number of tokens stored when running on the data
 * @return An array of tokens that contain a concise form of LZ77 data, 
 *         either literal or length-distance entries stored in raw data form 
 */
lz_token_t* lz_compress_tokens(const unsigned char* data, size_t len, size_t* num_tokens) {
    if (!data || !num_tokens) return NULL;
    
    // Handle empty input
    if (len == 0) {
        *num_tokens = 0;
        return malloc(sizeof(lz_token_t));  // Return valid pointer
    }
    
    size_t cap = len + 1;
    lz_token_t* tokens = malloc(cap * sizeof(lz_token_t));
    if (!tokens) return NULL;
    
    // Allocate hash table and chain
    int* head = malloc(HASH_SIZE * sizeof(int));
    int* prev = malloc(WINDOW_SIZE * sizeof(int));
    if (!head || !prev) {
        free(tokens);
        free(head);
        free(prev);
        return NULL;
    }
    
    // Initialize hash table to -1 (no match)
    for (int i = 0; i < HASH_SIZE; i++) head[i] = -1;
    
    size_t count = 0;
    size_t pos = 0;

    while (pos < len) {
        size_t best_offset = 0;
        int match_len = 0;
        
        if (pos + MIN_MATCH <= len) {
            match_len = find_match_hash(data, pos, len, head, prev, &best_offset);
        }

        if (match_len >= MIN_MATCH) {
            tokens[count].is_literal = 0;
            tokens[count].literal = 0;
            tokens[count].length = (unsigned int)match_len;
            tokens[count].distance = (unsigned int)best_offset;
            count++;
            
            // Update hash table for all positions in the match
            for (int i = 0; i < match_len && pos < len; i++) {
                if (pos + MIN_MATCH <= len) {
                    unsigned int h = hash3(data + pos);
                    prev[pos & (WINDOW_SIZE - 1)] = head[h];
                    head[h] = (int)pos;
                }
                pos++;
            }
        } else {
            tokens[count].is_literal = 1;
            tokens[count].literal = data[pos];
            tokens[count].length = 0;
            tokens[count].distance = 0;
            count++;
            
            // Update hash table for this position
            if (pos + MIN_MATCH <= len) {
                unsigned int h = hash3(data + pos);
                prev[pos & (WINDOW_SIZE - 1)] = head[h];
                head[h] = (int)pos;
            }
            pos++;
        }

        // Grow tokens array if needed
        if (count >= cap) {
            cap *= 2;
            lz_token_t* tmp = realloc(tokens, cap * sizeof(lz_token_t));
            if (!tmp) { 
                free(tokens); 
                free(head);
                free(prev);
                return NULL; 
            }
            tokens = tmp;
        }
    }
    
    free(head);
    free(prev);
    
    *num_tokens = count;
    return tokens;
}