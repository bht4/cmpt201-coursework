#define _XOPEN_SOURCE 600
#include "blockchain.h"
#include <openssl/evp.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define handle_error(msg)                                                                          \
  do {                                                                                             \
    perror(msg);                                                                                   \
    exit(EXIT_FAILURE);                                                                            \
  } while (0)

int hash_with_SHA256(struct block_core *core, unsigned char hash[SHA256_DIGEST_LENGTH]) {
  unsigned int hash_len;

  EVP_MD_CTX *ctx = EVP_MD_CTX_new();
  if (ctx == NULL) {
    return -1;
  }

  if (!EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) || !EVP_DigestUpdate(ctx, core, sizeof(core)) ||
      !EVP_DigestFinal_ex(ctx, hash, &hash_len)) {
    EVP_MD_CTX_free(ctx);
    return -1;
  }

  EVP_MD_CTX_free(ctx);
  return 0;
}

int mine_block(struct block_core *core, unsigned char hash[SHA256_DIGEST_LENGTH],
               unsigned char difficulty[SHA256_DIGEST_LENGTH]) {
  while (core->nonce <= UINT32_MAX) {
    if (hash_with_SHA256(core, hash) == -1) {
      return -1;
    }

    if (hash <= difficulty) {
      break;
    }

    core->nonce++;
  }

  return 0;
}

int bc_init(struct blockchain *bc, unsigned char difficulty[SHA256_DIGEST_LENGTH]) {
  bc->blocks = NULL;
  bc->count = 0;
  bc->difficulty = difficulty;

  return 0;
}

int bc_add_block(struct blockchain *bc, const unsigned char data[DATA_SIZE]) {
  struct block block;
  struct block_core core;

  // Current index can be derived through `count` from the chain
  core.index = bc->count;

  // Get the current timestamp to record when the block was created
  struct timespec *current_tp;
  if (clock_gettime(CLOCK_REALTIME, current_tp) == -1) {
    handle_error("clock_gettime");
  }

  core.timestamp = *current_tp;

  // Store the actual data
  memcpy(core.data, data, DATA_SIZE);

  // Store the hash of the previous block
  if (bc->count == 0) { // First block in the chain, previous block doesn't exist yet
    memcpy(core.p_hash, 0, SHA256_DIGEST_LENGTH);
  } else {
    memcpy(core.p_hash, bc->blocks[bc->count - 1].hash, SHA256_DIGEST_LENGTH);
  }

  // Specify nonce value
  core.nonce = 0;

  block.core = core;

  // Hash the current block
  if (bc->difficulty == NULL) {
    if (hash_with_SHA256(&core, &block.hash) == -1) {
      handle_error("hash");
    }
  } else {
    if (mine_block(&core, &block.hash, bc->difficulty) == -1) {
      handle_error("mining");
    }
  }

  // Append to blockchain
  bc->blocks[bc->count++] = block;
}

int bc_verify(struct blockchain *bc);
