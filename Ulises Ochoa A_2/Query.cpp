// ============================================================
// Query.cpp - Consultas a la base de datos UNI e impresión
// de las tablas en consola, con bordes.
// Lenguaje de Programación II - Actividades 2 y 3
// Alumno: Oscar Ulises Ochoa
//
// Las declaraciones están en Query.h. La conexión la hace
// Main.cpp; aquí solo se ejecutan las consultas SELECT sobre
// la conexión ya abierta.
// ============================================================

#include "Query.h"

#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include <sql.h>
#include <sqlext.h>

using namespace std;

// Imprime una línea de borde: +------+------+
void imprimirBorde(const vector<int>& anchos) {
    cout << "+";
    for (size_t i = 0; i < anchos.size(); i++) {
        cout << string(anchos[i] + 2, '-') << "+";
    }
    cout << "\n";
}

// Imprime una fila: | dato | dato |
void imprimirFila(const vector<string>& celdas, const vector<int>& anchos) {
    cout << "|";
    for (size_t i = 0; i < celdas.size(); i++) {
        cout << " " << celdas[i];
        cout << string(anchos[i] - (int)celdas[i].size(), ' ');
        cout << " |";
    }
    cout << "\n";
}

// Ejecuta la consulta y la imprime como tabla con bordes.
// Si conDatos es false, la consulta trae 0 filas y solo se
// imprimen los encabezados (Actividad 2).
void imprimirTabla(SQLHDBC hdbc, const string& titulo, const string& consulta) {
    SQLHSTMT hstmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hdbc, &hstmt);

    if (SQLExecDirect(hstmt, (SQLCHAR*)consulta.c_str(), SQL_NTS) != SQL_SUCCESS) {
        cout << "Error al ejecutar la consulta de " << titulo << "\n";
        SQLFreeHandle(SQL_HANDLE_STMT, hstmt);
        return;
    }

    // Encabezados de las columnas
    SQLSMALLINT numColumnas = 0;
    SQLNumResultCols(hstmt, &numColumnas);
    vector<string> encabezados;
    for (SQLSMALLINT i = 1; i <= numColumnas; i++) {
        SQLCHAR nombre[128];
        SQLSMALLINT nombreLen = 0;
        SQLDescribeCol(hstmt, i, nombre, sizeof(nombre), &nombreLen,
                       NULL, NULL, NULL, NULL);
        encabezados.push_back((char*)nombre);
    }

    // Filas de datos (en la Actividad 2 la consulta no trae filas)
    vector<vector<string> > filas;
    while (SQLFetch(hstmt) == SQL_SUCCESS) {
        vector<string> fila;
        for (SQLSMALLINT i = 1; i <= numColumnas; i++) {
            SQLCHAR valor[256];
            SQLLEN indicador = 0;
            SQLGetData(hstmt, i, SQL_C_CHAR, valor, sizeof(valor), &indicador);
            if (indicador == SQL_NULL_DATA) fila.push_back("NULL");
            else fila.push_back((char*)valor);
        }
        filas.push_back(fila);
    }
    SQLFreeHandle(SQL_HANDLE_STMT, hstmt);

    // Ancho de cada columna: el mayor entre encabezado y datos
    vector<int> anchos;
    for (size_t i = 0; i < encabezados.size(); i++) {
        int ancho = (int)encabezados[i].size();
        for (size_t f = 0; f < filas.size(); f++) {
            if ((int)filas[f][i].size() > ancho) ancho = (int)filas[f][i].size();
        }
        anchos.push_back(ancho);
    }

    cout << "\nTabla: " << titulo << "\n";
    imprimirBorde(anchos);
    imprimirFila(encabezados, anchos);
    imprimirBorde(anchos);
    for (size_t f = 0; f < filas.size(); f++) {
        imprimirFila(filas[f], anchos);
    }
    if (!filas.empty()) imprimirBorde(anchos);
}

// Imprime las 4 tablas de la Actividad 1.
// Actividad 2: WHERE 1 = 0 -> solo encabezados, sin filas.
// Actividad 3: sin filtro -> encabezados y datos.
void mostrarTablas(SQLHDBC hdbc, bool conDatos) {
    string filtro = conDatos ? "" : " WHERE 1 = 0";
    imprimirTabla(hdbc, "CentrosTrabajo",
                  "SELECT ClaveCentro, NombreCentro, Ciudad FROM CentrosTrabajo" + filtro);
    imprimirTabla(hdbc, "Puestos",
                  "SELECT ClavePuesto, NombrePuesto, DescripcionPuesto FROM Puestos" + filtro);
    imprimirTabla(hdbc, "Empleados",
                  "SELECT NumeroEmpleado, Nombre, ApellidoPaterno, ApellidoMaterno, "
                  "FechaNacimiento, RFC, ClaveCentro, ClavePuesto, EsDirectivo "
                  "FROM Empleados" + filtro);
    imprimirTabla(hdbc, "Directivos",
                  "SELECT NumeroEmpleado, NumeroCentroSupervisa, PrestacionCombustible "
                  "FROM Directivos" + filtro);
}
