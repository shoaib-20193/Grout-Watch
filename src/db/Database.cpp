#include "Database.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

namespace gw {
namespace db {

Statement::Statement(sqlite3* db, const std::string& sql)
    : db_(db), stmt_(nullptr) {
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt_, nullptr);
    if (rc != SQLITE_OK) {
        std::string msg = "SQLite prepare failed: ";
        msg += sqlite3_errmsg(db_);
        throw std::runtime_error(msg);
    }
}

Statement::~Statement() {
    if (stmt_ != nullptr) {
        sqlite3_finalize(stmt_);
        stmt_ = nullptr;
    }
}

void Statement::bindInt(int index, int value) {
    if (sqlite3_bind_int(stmt_, index, value) != SQLITE_OK) {
        throw std::runtime_error(std::string("SQLite bindInt failed: ") + sqlite3_errmsg(db_));
    }
}

void Statement::bindDouble(int index, double value) {
    if (sqlite3_bind_double(stmt_, index, value) != SQLITE_OK) {
        throw std::runtime_error(std::string("SQLite bindDouble failed: ") + sqlite3_errmsg(db_));
    }
}

void Statement::bindText(int index, const std::string& value) {
    if (sqlite3_bind_text(stmt_, index, value.c_str(), static_cast<int>(value.size()), SQLITE_TRANSIENT) != SQLITE_OK) {
        throw std::runtime_error(std::string("SQLite bindText failed: ") + sqlite3_errmsg(db_));
    }
}

void Statement::bindNull(int index) {
    if (sqlite3_bind_null(stmt_, index) != SQLITE_OK) {
        throw std::runtime_error(std::string("SQLite bindNull failed: ") + sqlite3_errmsg(db_));
    }
}

bool Statement::stepRow() {
    int rc = sqlite3_step(stmt_);
    if (rc == SQLITE_ROW) {
        return true;
    }
    if (rc == SQLITE_DONE) {
        return false;
    }
    throw std::runtime_error(std::string("SQLite stepRow failed: ") + sqlite3_errmsg(db_));
}

void Statement::stepDone() {
    int rc = sqlite3_step(stmt_);
    if (rc != SQLITE_DONE && rc != SQLITE_ROW) {
        throw std::runtime_error(std::string("SQLite stepDone failed: ") + sqlite3_errmsg(db_));
    }
}

void Statement::reset() {
    sqlite3_reset(stmt_);
    sqlite3_clear_bindings(stmt_);
}

int Statement::columnInt(int col) const {
    return sqlite3_column_int(stmt_, col);
}

double Statement::columnDouble(int col) const {
    return sqlite3_column_double(stmt_, col);
}

std::string Statement::columnText(int col) const {
    const unsigned char* txt = sqlite3_column_text(stmt_, col);
    if (txt == nullptr) {
        return std::string();
    }
    return reinterpret_cast<const char*>(txt);
}

bool Statement::isNull(int col) const {
    return sqlite3_column_type(stmt_, col) == SQLITE_NULL;
}

Transaction::Transaction(sqlite3* db)
    : db_(db), committed_(false) {
    char* err = nullptr;
    int rc = sqlite3_exec(db_, "BEGIN IMMEDIATE TRANSACTION;", nullptr, nullptr, &err);
    if (rc != SQLITE_OK) {
        std::string msg = err ? err : sqlite3_errmsg(db_);
        if (err) sqlite3_free(err);
        throw std::runtime_error("Failed to begin transaction: " + msg);
    }
}

Transaction::~Transaction() {
    if (!committed_ && db_ != nullptr) {
        sqlite3_exec(db_, "ROLLBACK;", nullptr, nullptr, nullptr);
    }
}

void Transaction::commit() {
    if (committed_) {
        return;
    }
    char* err = nullptr;
    int rc = sqlite3_exec(db_, "COMMIT;", nullptr, nullptr, &err);
    if (rc != SQLITE_OK) {
        std::string msg = err ? err : sqlite3_errmsg(db_);
        if (err) sqlite3_free(err);
        throw std::runtime_error("Failed to commit transaction: " + msg);
    }
    committed_ = true;
}

Database::Database() : db_(nullptr) {}

Database::~Database() {
    close();
}

void Database::ensureParentDirectory(const std::string& filePath) {
    if (filePath == ":memory:") {
        return;
    }
    for (size_t i = 0; i < filePath.size(); ++i) {
        if (filePath[i] == '/' || filePath[i] == '\\') {
            std::string sub = filePath.substr(0, i);
            if (!sub.empty() && sub[sub.size() - 1] != ':') {
#ifdef _WIN32
                _mkdir(sub.c_str());
#else
                mkdir(sub.c_str(), 0755);
#endif
            }
        }
    }
}

std::string Database::readFileText(const std::string& filePath) {
    std::ifstream ifs(filePath.c_str(), std::ios::in | std::ios::binary);
    if (!ifs.is_open()) {
        throw std::runtime_error("Unable to open SQL file: " + filePath);
    }
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

void Database::open(const std::string& dbPath) {
    close();
    ensureParentDirectory(dbPath);
    int rc = sqlite3_open(dbPath.c_str(), &db_);
    if (rc != SQLITE_OK) {
        std::string msg = db_ ? sqlite3_errmsg(db_) : "Unknown SQLite open error";
        close();
        throw std::runtime_error("Failed to open SQLite DB '" + dbPath + "': " + msg);
    }
    path_ = dbPath;
    execScript("PRAGMA foreign_keys = ON;");
    execScript("PRAGMA busy_timeout = 3000;");
}

void Database::close() {
    if (db_ != nullptr) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
    path_.clear();
}

void Database::execScript(const std::string& sql) {
    if (db_ == nullptr) {
        throw std::runtime_error("Database is not open");
    }
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::string msg = errMsg ? errMsg : sqlite3_errmsg(db_);
        if (errMsg) sqlite3_free(errMsg);
        throw std::runtime_error("SQLite execScript failed: " + msg);
    }
}

void Database::initializeSchemaAndSeed(const std::string& schemaFilePath, const std::string& seedFilePath) {
    std::string schemaSql = readFileText(schemaFilePath);
    execScript(schemaSql);
    execScript("PRAGMA foreign_keys = ON;");

    int movieCount = 0;
    {
        Statement stmt(db_, "SELECT COUNT(*) FROM movies;");
        if (stmt.stepRow()) {
            movieCount = stmt.columnInt(0);
        }
    }

    if (movieCount == 0 && !seedFilePath.empty()) {
        std::string seedSql = readFileText(seedFilePath);
        Transaction tx(db_);
        execScript(seedSql);
        tx.commit();
    }
}

bool Database::applyIdempotentCatalog(const std::string& expansionFilePath) {
    if (expansionFilePath.empty()) {
        return false;
    }
    std::ifstream probe(expansionFilePath.c_str(), std::ios::in | std::ios::binary);
    if (!probe.is_open()) {
        return false;
    }
    std::ostringstream oss;
    oss << probe.rdbuf();
    std::string sql = oss.str();
    if (sql.empty()) {
        return false;
    }

    execScript("PRAGMA foreign_keys = ON;");
    Transaction tx(db_);
    execScript(sql);
    {
        Statement fkCheck(db_, "PRAGMA foreign_key_check;");
        if (fkCheck.stepRow()) {
            throw std::runtime_error("Foreign key check failed after catalog import");
        }
    }
    tx.commit();
    return true;
}

sqlite3* Database::handle() const {
    return db_;
}

const std::string& Database::path() const {
    return path_;
}

bool Database::safeRemoveTestDatabase(const std::string& dbPath) {
    // Only allow deleting paths clearly designated as test databases
    bool isTestPath = (dbPath.find("groutwatch_test") != std::string::npos) ||
                      (dbPath.find("_test.db") != std::string::npos);
    if (!isTestPath) {
        throw std::runtime_error("Refusing to delete non-test database path: " + dbPath);
    }
    std::remove((dbPath + "-wal").c_str());
    std::remove((dbPath + "-shm").c_str());
    return std::remove(dbPath.c_str()) == 0;
}

} // namespace db
} // namespace gw
