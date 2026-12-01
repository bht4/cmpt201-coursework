#define _XOPEN_SOURCE 600
#include "blockchain.h"
#include <openssl/evp.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

int hash_with_SHA256(struct block_core *core, unsigned char hash[SHA256_DIGEST_LENGTH]) {
  unsigned int hash_len;

  EVP_MD_CTX *ctx = EVP_MD_CTX_new();
  if (ctx == NULL) {
    return -1;
  }

  if (!EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) ||
      !EVP_DigestUpdate(ctx, core, sizeof(struct block_core)) ||
      !EVP_DigestFinal_ex(ctx, hash, &hash_len)) {
    EVP_MD_CTX_free(ctx);
    return -1;
  }

  EVP_MD_CTX_free(ctx);
  return 0;
}

int mine_block(struct block *block, unsigned char difficulty[SHA256_DIGEST_LENGTH]) {
  while (1) {
    if (hash_with_SHA256(&block->core, block->hash) == -1) {
      return -1;
    }

    if (memcmp(block->hash, difficulty, SHA256_DIGEST_LENGTH) <= 0) {
      break;
    }

    if (block->core.nonce == UINT32_MAX) {
      // Tried every possible nonce values
      return -1;
    }

    block->core.nonce++;
  }

  return 0;
}

int bc_init(struct blockchain *bc, unsigned char difficulty[SHA256_DIGEST_LENGTH]) {
  memset(bc, 0, sizeof(struct blockchain));
  bc->count = 0;

  if (difficulty == NULL) {
    // Since difficult isn't specified, any hash results should be valid
    // The maximum bytes `unsigned char` can hold are 255 bytes
    memset(bc->difficulty, 0xFF, SHA256_DIGEST_LENGTH);
  } else {
    memcpy(bc->difficulty, difficulty, SHA256_DIGEST_LENGTH);
  }

  return 0;
}

int bc_add_block(struct blockchain *bc, const unsigned char data[DATA_SIZE]) {
  struct block *block = &bc->blocks[bc->count];
  memset(block, 0, sizeof(struct block)); // This auto makes p_hash and nonce to default to 0

  // Current index can be derived through `count` from the chain
  block->core.index = bc->count;

  // Get the current timestamp to record when the block was created
  if (clock_gettime(CLOCK_REALTIME, &block->core.timestamp) == -1) {
    return -1;
  }

  // Store the actual data
  memcpy(block->core.data, data, DATA_SIZE);

  // Store the hash of the previous block
  if (bc->count > 0) {
    memcpy(block->core.p_hash, bc->blocks[bc->count - 1].hash, SHA256_DIGEST_LENGTH);
  }

  // Hash the current block
  if (mine_block(block, bc->difficulty) == -1) {
    return -1;
  }

  bc->count++;
  return 0;
}

int bc_verify(struct blockchain *bc) {
  unsigned char zeros_hash[SHA256_DIGEST_LENGTH] = {0};
  // Verify each block independently
  for (size_t i = 0; i < bc->count; i++) {
    struct block *block = &bc->blocks[i];

    // Check if the index is correct
    if (block->core.index != i) {
      return -1;
    }

    // Check if the hash is correct and satisfies the difficult condition
    unsigned char computed_hash[SHA256_DIGEST_LENGTH];
    if (hash_with_SHA256(&block->core, computed_hash) == -1) {
      return -1;
    }

    if (memcmp(block->hash, computed_hash, SHA256_DIGEST_LENGTH) != 0) {
      return -1;
    }

    if (memcmp(block->hash, bc->difficulty, SHA256_DIGEST_LENGTH) > 0) {
      return -1;
    }

    // Check if the previous hash stored is correct
    const unsigned char *expected_p_hash = (i == 0) ? zeros_hash : bc->blocks[i - 1].hash;
    if (memcmp(block->core.p_hash, expected_p_hash, SHA256_DIGEST_LENGTH) != 0) {
      return -1;
    }
  }

  return 0;
}
