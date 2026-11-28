// Compile the generated upstream amalgamation unchanged, then expose the
// narrow internal bridge used by WCDB's repair implementation. This file is
// deliberately outside repo/ so the downloaded SQLCipher checkout stays
// pristine.
#define sqlite3Codec sqlcipher_internal_sqlite3Codec
#define sqlcipher_set_default_use_hmac sqlcipher_internal_set_default_use_hmac
#include "sqlite3.c"
#undef sqlite3Codec
#undef sqlcipher_set_default_use_hmac

void *sqlite3Codec(void *context, void *data, unsigned int page, int mode)
{
    return sqlcipher_internal_sqlite3Codec(context, data, page, mode);
}

int sqlcipher_codec_ctx_get_reservesize(void *context)
{
    codec_ctx *codec = (codec_ctx *) context;
    return codec == 0 ? 0 : codec->reserve_sz;
}

void *sqlite3_getCipherContext(sqlite3 *db, const char *schema)
{
    int index;
    Db *sqlite_db;
    if (db == 0 || schema == 0)
        return 0;
    index = sqlcipher_find_db_index(db, schema);
    if (index < 0 || index >= db->nDb)
        return 0;
    sqlite_db = &db->aDb[index];
    if (sqlite_db->pBt == 0)
        return 0;
    return sqlcipherPagerGetCodec(sqlite3BtreePager(sqlite_db->pBt));
}

int sqlcipher_set_default_hmac_algorithm(int algorithm)
{
    if (algorithm < SQLCIPHER_HMAC_SHA1 || algorithm > SQLCIPHER_HMAC_SHA512)
        return SQLITE_ERROR;
    default_hmac_algorithm = algorithm;
    return SQLITE_OK;
}

int sqlcipher_set_default_kdf_algorithm(int algorithm)
{
    if (algorithm < SQLCIPHER_PBKDF2_HMAC_SHA1
        || algorithm > SQLCIPHER_PBKDF2_HMAC_SHA512)
        return SQLITE_ERROR;
    default_kdf_algorithm = algorithm;
    return SQLITE_OK;
}

void sqlcipher_set_default_kdf_iter(int iterations)
{
    if (iterations > 0)
        default_kdf_iter = iterations;
}

void sqlcipher_set_default_use_hmac(int use_hmac)
{
    sqlcipher_internal_set_default_use_hmac(use_hmac);
}
