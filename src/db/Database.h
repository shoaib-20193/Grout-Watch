#ifndef GROUTWATCH_DB_DATABASE_H
#define GROUTWATCH_DB_DATABASE_H

#include <sqlite3.h>
#include <string>

namespace gw {
namespace db {

/**
 * @brief Non-copyable RAII wrapper around sqlite3_stmt for parameterized queries.
 */
class Statement {
public:
    Statement(sqlite3* db, const std::string& sql);
    ~Statement();

    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    void bindInt(int index, int value);
    void bindDouble(int index, double value);
    void bindText(int index, const std::string& value);
    void bindNull(int index);

    bool stepRow();
    void stepDone();
    void reset();

    int columnInt(int col) const;
    double columnDouble(int col) const;
    std::string columnText(int col) const;
    bool isNull(int col) const;

private:
    sqlite3* db_;
    sqlite3_stmt* stmt_;
};

/**
 * @brief RAII transaction guard that rolls back automatically unless committed.
 */
class Transaction {
public:
    explicit Transaction(sqlite3* db);
    ~Transaction();

    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;

    void commit();

private:
    sqlite3* db_;
    bool committed_;
};

/**
 * @brief SQLite 3 database connection manager with foreign-key enforcement and file seeding.
 */
class Database {
public:
    Database();
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    // Opens (or creates) SQLite DB, sets PRAGMA foreign_keys = ON, and creates parent directory if needed.
    void open(const std::string& dbPath);

    // Closes SQLite connection.
    void close();

    // Initializes schema from schemaFilePath and seeds catalog from seedFilePath if movies table is empty.
    void initializeSchemaAndSeed(const std::string& schemaFilePath, const std::string& seedFilePath);

    // Applies an idempotent catalog SQL file inside a transaction and checks foreign key integrity.
    // Returns false if filePath does not exist or is empty.
    bool applyIdempotentCatalog(const std::string& expansionFilePath);

    // Executes raw SQL script (e.g. schema/seed loaded from file).
    void execScript(const std::string& sql);

    // Returns underlying sqlite3* handle.
    sqlite3* handle() const;

    // Returns opened file path.
    const std::string& path() const;

    // Safely deletes a test database file only after verifying path is clearly a test database.
    static bool safeRemoveTestDatabase(const std::string& dbPath);

private:
    sqlite3* db_;
    std::string path_;

    static std::string readFileText(const std::string& filePath);
    static void ensureParentDirectory(const std::string& filePath);
};

} // namespace db
} // namespace gw

#endif // GROUTWATCH_DB_DATABASE_H
