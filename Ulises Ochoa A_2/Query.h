// ============================================================
// Query.h - Declaración de las consultas a la base de datos UNI
// Lenguaje de Programación II - Actividades 2 y 3
// Alumno: Oscar Ulises Ochoa
//
// Las definiciones están en Query.cpp; Main.cpp solo incluye
// este encabezado y manda llamar mostrarTablas.
// ============================================================

#ifndef QUERY_H
#define QUERY_H

#include <string>
#include <sql.h>
#include <sqlext.h>

// Ejecuta la consulta y la imprime como tabla con bordes.
// Si la consulta no trae filas, solo se imprimen los
// encabezados (Actividad 2).
void imprimirTabla(SQLHDBC hdbc, const std::string& titulo, const std::string& consulta);

// Imprime las 4 tablas de la empresa UNI: CentrosTrabajo,
// Puestos, Empleados y Directivos.
// Si conDatos es false, las consultas no traen filas y solo
// se imprimen los encabezados (Actividad 2); si es true, se
// imprimen también los datos (Actividad 3).
void mostrarTablas(SQLHDBC hdbc, bool conDatos);

#endif
