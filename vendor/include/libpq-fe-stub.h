/*
 * libpq-fe-stub.h — Vendored stub for zero-postgres C interop.
 *
 * Declares only the libpq surface that zero-postgres wraps.
 * The real libpq is linked at build time via pkg-config or explicit lib path.
 * This stub is used by the Zero compiler for type-model extraction only.
 *
 * Based on libpq-fe.h from PostgreSQL 15+. Apache-2.0 wrapper; libpq itself
 * is released under the PostgreSQL License.
 */

#ifndef LIBPQ_FE_STUB_H
#define LIBPQ_FE_STUB_H

/* Opaque connection and result handles — represented as pointers */
typedef struct pg_conn PGconn;
typedef struct pg_result PGresult;

/* Connection status */
typedef enum {
    CONNECTION_OK = 0,
    CONNECTION_BAD = 1
} ConnStatusType;

/* Result status */
typedef enum {
    PGRES_EMPTY_QUERY = 0,
    PGRES_COMMAND_OK = 1,
    PGRES_TUPLES_OK = 2,
    PGRES_FATAL_ERROR = 7
} ExecStatusType;

/* Core connection functions */
PGconn *PQconnectdb(const char *conninfo);
ConnStatusType PQstatus(const PGconn *conn);
char *PQerrorMessage(const PGconn *conn);
void PQfinish(PGconn *conn);

/* Query execution */
PGresult *PQexec(PGconn *conn, const char *query);
ExecStatusType PQresultStatus(const PGresult *res);
void PQclear(PGresult *res);

/* Parameterized query execution */
PGresult *PQexecParams(PGconn *conn,
                       const char *command,
                       int nParams,
                       const unsigned int *paramTypes,
                       const char *const *paramValues,
                       const int *paramLengths,
                       const int *paramFormats,
                       int resultFormat);

/* Prepared statement support */
PGresult *PQprepare(PGconn *conn,
                    const char *stmtName,
                    const char *query,
                    int nParams,
                    const unsigned int *paramTypes);
PGresult *PQexecPrepared(PGconn *conn,
                         const char *stmtName,
                         int nParams,
                         const char *const *paramValues,
                         const int *paramLengths,
                         const int *paramFormats,
                         int resultFormat);

/* Result inspection */
int PQntuples(const PGresult *res);
int PQnfields(const PGresult *res);
char *PQgetvalue(const PGresult *res, int row_number, int column_number);
char *PQfname(const PGresult *res, int column_number);

/* Null cell detection */
int PQgetisnull(const PGresult *res, int row_number, int column_number);

#endif /* LIBPQ_FE_STUB_H */
