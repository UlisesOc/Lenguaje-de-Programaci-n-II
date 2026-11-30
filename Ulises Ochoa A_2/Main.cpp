// ============================================================
// Lenguaje de Programación II - Actividades 2 y 3
// Empresa UNI: conexión de C++ a la base de datos UNI (SQL Server)
// Alumno: Oscar Ulises Ochoa
//
// Estructura como la de la Tutoría 2 del profesor:
//   Main.cpp  -> la conexión ODBC y el programa principal.
//   Query.h   -> la declaración de las consultas.
//   Query.cpp -> las consultas y la impresión de las tablas.
//
// Adaptado a Mac: sin windows.h, con el driver ODBC de SQL Server
// y el servidor en el contenedor Docker de la Actividad 1
// (127.0.0.1, puerto 1433).
//
// Uso:
//   ./Main vacio   -> Actividad 2: imprime las 4 tablas SOLO con
//                     sus encabezados (sin datos), con bordes.
//   ./Main datos   -> Actividad 3: imprime las 4 tablas CON datos.
//   ./Main         -> sin argumento, se comporta como "vacio".
//
// Compilar en la Mac (después de instalar el compilador y el
// driver ODBC de SQL Server):
//   clang++ -std=c++17 Main.cpp Query.cpp -I/opt/homebrew/include -L/opt/homebrew/lib -lodbc -o Main
// ============================================================

#include <iostream>
#include <string>
#include <sql.h>
#include <sqlext.h>

#include "Query.h"

using namespace std;

// ------------------------------------------------------------
// ÚNICO DATO POR AJUSTAR: la contraseña del usuario sa es la
// misma que se usó en la Actividad 1 para el contenedor Docker
// de SQL Server. El servidor y la base no cambian.
// ------------------------------------------------------------
const char* SERVIDOR = "127.0.0.1,1433";
const char* BASE     = "UNI";
const char* USUARIO  = "sa";
const char* PASSWORD = "TU_PASSWORD";   // <-- poner la de Docker

// Crea el entorno ODBC y se conecta a la base UNI.
// Devuelve true si la conexión se logró.
bool conectar(SQLHENV& henv, SQLHDBC& hdbc) {
    // 1. Se crea el entorno ODBC
    SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &henv);
    SQLSetEnvAttr(henv, SQL_ATTR_ODBC_VERSION, (void*)SQL_OV_ODBC3, 0);

    // 2. Se crea la conexión y se conecta a la base UNI
    SQLAllocHandle(SQL_HANDLE_DBC, henv, &hdbc);

    string cadena = string("DRIVER={ODBC Driver 18 for SQL Server};")
                  + "SERVER=" + SERVIDOR + ";"
                  + "DATABASE=" + BASE + ";"
                  + "UID=" + USUARIO + ";"
                  + "PWD=" + PASSWORD + ";"
                  + "TrustServerCertificate=yes;";

    SQLCHAR cadenaSalida[1024];
    SQLSMALLINT cadenaSalidaLen = 0;
    SQLRETURN resultado = SQLDriverConnect(
        hdbc, NULL, (SQLCHAR*)cadena.c_str(), SQL_NTS,
        cadenaSalida, sizeof(cadenaSalida), &cadenaSalidaLen,
        SQL_DRIVER_NOPROMPT);

    if (resultado != SQL_SUCCESS && resultado != SQL_SUCCESS_WITH_INFO) {
        cout << "No se pudo conectar a la base de datos UNI.\n";
        return false;
    }
    cout << "Conexion exitosa a la base de datos UNI.\n";
    return true;
}

int main(int argc, char* argv[]) {
    bool conDatos = (argc > 1 && string(argv[1]) == "datos");

    // 1. Se conecta a la base UNI
    SQLHENV henv;
    SQLHDBC hdbc;
    if (!conectar(henv, hdbc)) {
        return 1;
    }

    // 2. Se imprimen las 4 tablas de la Actividad 1.
    //    Las consultas están en Query.cpp.
    mostrarTablas(hdbc, conDatos);

    // 3. Se cierra la conexión
    SQLDisconnect(hdbc);
    SQLFreeHandle(SQL_HANDLE_DBC, hdbc);
    SQLFreeHandle(SQL_HANDLE_ENV, henv);
    return 0;
}
