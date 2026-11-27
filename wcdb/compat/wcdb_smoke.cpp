#include <WCDB/WCDBCpp.h>

int main()
{
    WCDB::Database database = WCDB::Database::createInMemoryDatabase();
    unsigned char key[] = "cgn-sqlcipher-smoke";
    database.setCipherKey(WCDB::UnsafeData(key, sizeof(key) - 1));
    return database.canOpen() ? 0 : 1;
}
