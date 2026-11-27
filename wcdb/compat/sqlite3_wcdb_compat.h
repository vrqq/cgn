#pragma once

#include <sqlite3.h>

#ifndef SQLITE_DEFAULT_LOCKING_MODE
#define SQLITE_DEFAULT_LOCKING_MODE 0
#endif
#ifndef SQLITE_DEFAULT_PAGE_SIZE
#define SQLITE_DEFAULT_PAGE_SIZE 4096
#endif
#ifndef SQLITE_DEFAULT_SYNCHRONOUS
#define SQLITE_DEFAULT_SYNCHRONOUS 1
#endif
#ifndef SQLITE_DEFAULT_WAL_AUTOCHECKPOINT
#define SQLITE_DEFAULT_WAL_AUTOCHECKPOINT 1000
#endif
#ifndef SQLITE_DEFAULT_WAL_SYNCHRONOUS
#define SQLITE_DEFAULT_WAL_SYNCHRONOUS 1
#endif
#ifndef SQLITE_OPEN_MAINDB_READONLY
#define SQLITE_OPEN_MAINDB_READONLY 0
#endif

#ifdef __cplusplus
extern "C" {
#endif

int sqlite3_lock_hook(
    void (*will_lock)(void *, const char *, int),
    void (*lock_changed)(void *, const char *, int),
    void (*will_shm_lock)(void *, const char *, int, int),
    void (*shm_lock_changed)(void *, const char *, void *, int, int),
    void *context);

int sqlite3_table_config(sqlite3 *db,
                         const char *schema,
                         const char *table,
                         int *is_autoincrement,
                         int *is_without_rowid,
                         int *is_virtual,
                         const char **integer_primary_key);
int sqlite3_table_config_auto_increment(sqlite3 *db, const char *table);
int sqlite3_schema_info(sqlite3 *db,
                        int *table_count,
                        int *index_count,
                        int *trigger_count);
int sqlite3_lock_checkpoint(sqlite3 *db, int lock);
void sqlite3_suspend(sqlite3 *db, int suspend);
int sqlite3_is_suspended(sqlite3 *db);
void sqlite3_unimpeded(sqlite3 *db, int unimpeded);
void sqlite3_revertCommitOrder(sqlite3 *db);
void *sqlite3_getCipherContext(sqlite3 *db, const char *schema);
void sqlite3_preload_pages_to_cache(sqlite3 *db);
void *sqlite3Codec(void *context, void *data, unsigned int page, int mode);
int sqlcipher_codec_ctx_get_reservesize(void *context);

int sqlcipher_find_db_index(sqlite3 *db, const char *schema);
void sqlcipherCodecGetKey(sqlite3 *db, int index, void **key, int *key_size);
void sqlite3CodecGetKey(sqlite3 *db, int index, void **key, int *key_size);

void sqlite3_wal_checkpoint_handler(
    sqlite3 *db,
    void (*begin)(void *, int, int, int, int),
    void (*page)(void *, int, void *, int),
    void (*finish)(void *, int, int, int, int),
    void *context);

int sqlcipher_set_default_hmac_algorithm(int algorithm);
int sqlcipher_set_default_kdf_algorithm(int algorithm);
void sqlcipher_set_default_kdf_iter(int iterations);
void sqlcipher_set_default_use_hmac(int use_hmac);

#ifdef __cplusplus
}
#endif
