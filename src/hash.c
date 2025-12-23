/*
 * hash.c — Buffered file hashing using SHA-256
 *
 * Implements SHA-256 from scratch per FIPS 180-4 for maximum portability.
 * No external dependencies (no OpenSSL required).
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "dupfind.h"

/* ============================================================================
 * SHA-256 Implementation (FIPS 180-4)
 * ============================================================================ */

/* Initial hash values (first 32 bits of fractional parts of square roots of first 8 primes) */
static const uint32_t SHA256_H0[8] = {
    0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
    0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
};

/* Round constants (first 32 bits of fractional parts of cube roots of first 64 primes) */
static const uint32_t SHA256_K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
    0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
    0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
    0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

/* SHA-256 context */
struct sha256_ctx {
    uint32_t state[8];      /* Current hash state */
    uint8_t buffer[64];     /* Partial block buffer */
    size_t buffer_len;      /* Bytes in buffer */
    uint64_t total_len;     /* Total bytes processed */
};

/* Rotate right */
static inline uint32_t rotr(uint32_t x, int n)
{
    return (x >> n) | (x << (32 - n));
}

/* SHA-256 functions */
#define CH(x, y, z)  (((x) & (y)) ^ (~(x) & (z)))
#define MAJ(x, y, z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define SIGMA0(x)    (rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22))
#define SIGMA1(x)    (rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25))
#define sigma0(x)    (rotr(x, 7) ^ rotr(x, 18) ^ ((x) >> 3))
#define sigma1(x)    (rotr(x, 17) ^ rotr(x, 19) ^ ((x) >> 10))

static void sha256_init(struct sha256_ctx *ctx)
{
    memcpy(ctx->state, SHA256_H0, sizeof(SHA256_H0));
    ctx->buffer_len = 0;
    ctx->total_len = 0;
}

/* Process a single 512-bit block */
static void sha256_process_block(struct sha256_ctx *ctx, const uint8_t *block)
{
    uint32_t W[64];
    uint32_t a, b, c, d, e, f, g, h;
    int i;

    /* Prepare message schedule */
    for (i = 0; i < 16; i++) {
        W[i] = ((uint32_t)block[i * 4] << 24) |
               ((uint32_t)block[i * 4 + 1] << 16) |
               ((uint32_t)block[i * 4 + 2] << 8) |
               ((uint32_t)block[i * 4 + 3]);
    }
    for (i = 16; i < 64; i++) {
        W[i] = sigma1(W[i - 2]) + W[i - 7] + sigma0(W[i - 15]) + W[i - 16];
    }

    /* Initialize working variables */
    a = ctx->state[0];
    b = ctx->state[1];
    c = ctx->state[2];
    d = ctx->state[3];
    e = ctx->state[4];
    f = ctx->state[5];
    g = ctx->state[6];
    h = ctx->state[7];

    /* 64 rounds */
    for (i = 0; i < 64; i++) {
        uint32_t T1 = h + SIGMA1(e) + CH(e, f, g) + SHA256_K[i] + W[i];
        uint32_t T2 = SIGMA0(a) + MAJ(a, b, c);
        h = g;
        g = f;
        f = e;
        e = d + T1;
        d = c;
        c = b;
        b = a;
        a = T1 + T2;
    }

    /* Add to state */
    ctx->state[0] += a;
    ctx->state[1] += b;
    ctx->state[2] += c;
    ctx->state[3] += d;
    ctx->state[4] += e;
    ctx->state[5] += f;
    ctx->state[6] += g;
    ctx->state[7] += h;
}

static void sha256_update(struct sha256_ctx *ctx, const uint8_t *data, size_t len)
{
    ctx->total_len += len;

    /* If we have buffered data, try to complete a block */
    if (ctx->buffer_len > 0) {
        size_t to_copy = 64 - ctx->buffer_len;
        if (to_copy > len) {
            to_copy = len;
        }
        memcpy(ctx->buffer + ctx->buffer_len, data, to_copy);
        ctx->buffer_len += to_copy;
        data += to_copy;
        len -= to_copy;

        if (ctx->buffer_len == 64) {
            sha256_process_block(ctx, ctx->buffer);
            ctx->buffer_len = 0;
        }
    }

    /* Process complete blocks */
    while (len >= 64) {
        sha256_process_block(ctx, data);
        data += 64;
        len -= 64;
    }

    /* Buffer remaining data */
    if (len > 0) {
        memcpy(ctx->buffer, data, len);
        ctx->buffer_len = len;
    }
}

static void sha256_final(struct sha256_ctx *ctx, uint8_t *digest)
{
    uint64_t bit_len = ctx->total_len * 8;
    size_t pad_len;
    uint8_t pad[72];  /* Max padding: 64 + 8 bytes */
    int i;

    /* Pad message */
    pad_len = (ctx->buffer_len < 56) ? (56 - ctx->buffer_len) : (120 - ctx->buffer_len);
    memset(pad, 0, pad_len);
    pad[0] = 0x80;

    /* Append length in big-endian */
    pad[pad_len++] = (uint8_t)(bit_len >> 56);
    pad[pad_len++] = (uint8_t)(bit_len >> 48);
    pad[pad_len++] = (uint8_t)(bit_len >> 40);
    pad[pad_len++] = (uint8_t)(bit_len >> 32);
    pad[pad_len++] = (uint8_t)(bit_len >> 24);
    pad[pad_len++] = (uint8_t)(bit_len >> 16);
    pad[pad_len++] = (uint8_t)(bit_len >> 8);
    pad[pad_len++] = (uint8_t)(bit_len);

    sha256_update(ctx, pad, pad_len);

    /* Output hash in big-endian */
    for (i = 0; i < 8; i++) {
        digest[i * 4]     = (uint8_t)(ctx->state[i] >> 24);
        digest[i * 4 + 1] = (uint8_t)(ctx->state[i] >> 16);
        digest[i * 4 + 2] = (uint8_t)(ctx->state[i] >> 8);
        digest[i * 4 + 3] = (uint8_t)(ctx->state[i]);
    }
}

/* ============================================================================
 * Public API
 * ============================================================================ */

int hash_file(const char *path, char *out_hash)
{
    FILE *fp;
    struct sha256_ctx ctx;
    uint8_t buffer[HASH_BUFFER_SIZE];
    uint8_t digest[SHA256_DIGEST_SIZE];
    size_t nread;
    int i;
    static const char hex_chars[] = "0123456789abcdef";

    fp = fopen(path, "rb");
    if (fp == NULL) {
        err_errno("cannot open '%s' for hashing", path);
        return -1;
    }

    sha256_init(&ctx);

    while ((nread = fread(buffer, 1, sizeof(buffer), fp)) > 0) {
        sha256_update(&ctx, buffer, nread);
    }

    if (ferror(fp)) {
        err_errno("error reading '%s'", path);
        fclose(fp);
        return -1;
    }

    fclose(fp);

    sha256_final(&ctx, digest);

    /* Convert to hex string */
    for (i = 0; i < SHA256_DIGEST_SIZE; i++) {
        out_hash[i * 2]     = hex_chars[(digest[i] >> 4) & 0x0f];
        out_hash[i * 2 + 1] = hex_chars[digest[i] & 0x0f];
    }
    out_hash[SHA256_DIGEST_SIZE * 2] = '\0';

    return 0;
}
