#include "sqlite3_wcdb_compat.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>

namespace {

std::mutex suspended_mutex;
std::unordered_map<sqlite3 *, bool> suspended_connections;

bool contains_case_insensitive(const char *text, const char *token)
{
    if (text == nullptr || token == nullptr)
        return false;
    std::string value(text);
    std::string needle(token);
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    std::transform(needle.begin(), needle.end(), needle.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return value.find(needle) != std::string::npos;
}

int count_schema_objects(sqlite3 *db, const char *type, int *result)
{
    sqlite3_stmt *statement = nullptr;
    const char *sql = "SELECT count(*) FROM sqlite_schema WHERE type=?1";
    int rc = sqlite3_prepare_v2(db, sql, -1, &statement, nullptr);
    if (rc == SQLITE_OK)
        rc = sqlite3_bind_text(statement, 1, type, -1, SQLITE_STATIC);
    if (rc == SQLITE_OK)
        rc = sqlite3_step(statement);
    if (rc == SQLITE_ROW) {
        *result = sqlite3_column_int(statement, 0);
        rc = SQLITE_OK;
    }
    sqlite3_finalize(statement);
    return rc;
}

} // namespace

extern "C" {

int sqlite3_lock_hook(void (*)(void *, const char *, int),
                      void (*)(void *, const char *, int),
                      void (*)(void *, const char *, int, int),
                      void (*)(void *, const char *, void *, int, int),
                      void *)
{
    return SQLITE_OK;
}

int sqlite3_table_config(sqlite3 *db,
                         const char *schema,
                         const char *table,
                         int *is_autoincrement,
                         int *is_without_rowid,
                         int *is_virtual,
                         const char **integer_primary_key)
{
    if (db == nullptr || table == nullptr)
        return SQLITE_MISUSE;

    if (is_autoincrement != nullptr)
        *is_autoincrement = 0;
    if (is_without_rowid != nullptr)
        *is_without_rowid = 0;
    if (is_virtual != nullptr)
        *is_virtual = 0;
    if (integer_primary_key != nullptr)
        *integer_primary_key = nullptr;

    char *sql = sqlite3_mprintf(
        "SELECT sql FROM \"%w\".sqlite_schema WHERE type='table' AND name=?1",
        schema == nullptr || *schema == '\0' ? "main" : schema);
    if (sql == nullptr)
        return SQLITE_NOMEM;

    sqlite3_stmt *statement = nullptr;
    int rc = sqlite3_prepare_v2(db, sql, -1, &statement, nullptr);
    sqlite3_free(sql);
    if (rc == SQLITE_OK)
        rc = sqlite3_bind_text(statement, 1, table, -1, SQLITE_STATIC);
    if (rc == SQLITE_OK)
        rc = sqlite3_step(statement);
    if (rc == SQLITE_ROW) {
        const char *definition = reinterpret_cast<const char *>(
            sqlite3_column_text(statement, 0));
        if (is_autoincrement != nullptr)
            *is_autoincrement = contains_case_insensitive(definition, "AUTOINCREMENT");
        if (is_without_rowid != nullptr)
            *is_without_rowid = contains_case_insensitive(definition, "WITHOUT ROWID");
        if (is_virtual != nullptr)
            *is_virtual = contains_case_insensitive(definition, "CREATE VIRTUAL TABLE");
        rc = SQLITE_OK;
    }
    sqlite3_finalize(statement);
    return rc;
}

int sqlite3_table_config_auto_increment(sqlite3 *, const char *)
{
    return SQLITE_OK;
}

int sqlite3_schema_info(sqlite3 *db,
                        int *table_count,
                        int *index_count,
                        int *trigger_count)
{
    if (db == nullptr || table_count == nullptr || index_count == nullptr
        || trigger_count == nullptr)
        return SQLITE_MISUSE;
    int rc = count_schema_objects(db, "table", table_count);
    if (rc == SQLITE_OK)
        rc = count_schema_objects(db, "index", index_count);
    if (rc == SQLITE_OK)
        rc = count_schema_objects(db, "trigger", trigger_count);
    return rc;
}

int sqlite3_lock_checkpoint(sqlite3 *, int)
{
    return SQLITE_OK;
}

void sqlite3_suspend(sqlite3 *db, int suspend)
{
    if (db == nullptr)
        return;
    {
        std::lock_guard<std::mutex> lock(suspended_mutex);
        suspended_connections[db] = suspend != 0;
    }
    if (suspend)
        sqlite3_interrupt(db);
}

int sqlite3_is_suspended(sqlite3 *db)
{
    std::lock_guard<std::mutex> lock(suspended_mutex);
    const auto found = suspended_connections.find(db);
    return found != suspended_connections.end() && found->second;
}

void sqlite3_unimpeded(sqlite3 *, int) {}
void sqlite3_revertCommitOrder(sqlite3 *) {}
void sqlite3_preload_pages_to_cache(sqlite3 *) {}

void sqlite3CodecGetKey(sqlite3 *db, int index, void **key, int *key_size)
{
    sqlcipherCodecGetKey(db, index, key, key_size);
}

void sqlite3_wal_checkpoint_handler(
    sqlite3 *,
    void (*)(void *, int, int, int, int),
    void (*)(void *, int, void *, int),
    void (*)(void *, int, int, int, int),
    void *)
{}

} // extern "C"
