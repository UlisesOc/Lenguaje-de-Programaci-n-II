// ============================================================
// Lenguaje de Programación II - Actividad 3
// Empresa UNI: programa en C++ conectado a la base de datos
// UNI (SQL Server) que captura empleados y muestra las
// tablas y el reporte de empleados.
// Alumno: Oscar Ulises Ochoa
//
// Todo el programa va en un solo archivo, Main.cpp, como el
// ejemplo de la Tutoría 3: primero las funciones y las
// clases, y al final el main con el menú. El orden es:
//   conectar         -> abre la conexión ODBC a la base UNI.
//   centroExiste     -> valida la clave del centro en el
//                       catálogo antes de guardar.
//   Empleado         -> clase base; su constructor calcula
//                       el RFC con el nombre y la fecha.
//   Directivo        -> clase derivada de Empleado.
//   capturarEmpleado -> pide los datos por consola y guarda.
//   imprimirTabla    -> ejecuta una consulta y la dibuja
//                       como tabla con bordes.
//   mostrarTablas    -> imprime las 4 tablas de la empresa.
//   imprimirReporte  -> imprime el reporte de empleados,
//                       que se arma con INNER JOIN, y el
//                       total.
//   main             -> conecta y muestra el menú.
//
// Adaptado a Mac: sin windows.h, con el driver ODBC de SQL
// Server y el servidor en el contenedor Docker de la
// Actividad 1 (127.0.0.1, puerto 1433).
//
// Uso:
//   ./Main         -> menú: 1 Capturar empleado, 2 Mostrar
//                     reporte, 3 Mostrar tablas, 4 Salir.
//   ./Main vacio   -> imprime las 4 tablas solo con sus
//                     encabezados (Actividad 2).
//   ./Main datos   -> imprime las 4 tablas con datos.
//
// Compilar en la Mac:
//   clang++ -std=c++17 Main.cpp -I/opt/homebrew/include -L/opt/homebrew/lib -lodbc -o Main
// ============================================================

#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include <cctype>
#include <memory>
#include <sql.h>
#include <sqlext.h>

using namespace std;

const char* SERVIDOR = "127.0.0.1,1433";
const char* BASE     = "UNI";
const char* USUARIO  = "sa";
const char* PASSWORD = "TU_PASSWORD";   // <-- poner la de Docker

// ---------- Funciones auxiliares ----------

// Convierte el texto a mayúsculas (para calcular el RFC).
string aMayusculas(string texto) {
    for (size_t i = 0; i < texto.size(); i++) {
        texto[i] = toupper((unsigned char)texto[i]);
    }
    return texto;
}

// Regresa la primera letra del texto, o X si está vacío.
string primeraLetra(const string& texto) {
    if (texto.empty()) return "X";
    return string(1, texto[0]);
}

// Duplica las comillas simples para no romper el SQL
// (por ejemplo, O'Neil queda O''Neil).
string escapar(const string& texto) {
    string salida;
    for (size_t i = 0; i < texto.size(); i++) {
        if (texto[i] == '\'') salida += "''";
        else salida += texto[i];
    }
    return salida;
}

// Quita los espacios sobrantes al inicio y al final.
string recortar(const string& texto) {
    size_t inicio = texto.find_first_not_of(" ");
    if (inicio == string::npos) return "";
    size_t fin = texto.find_last_not_of(" ");
    return texto.substr(inicio, fin - inicio + 1);
}

// Lee una línea completa de texto.
string leerTexto(const string& mensaje) {
    cout << mensaje;
    string texto;
    getline(cin, texto);
    return recortar(texto);
}

// Lee un número entero. Si escriben letras, limpia la
// entrada y regresa false.
bool leerEntero(const string& mensaje, int& valor) {
    cout << mensaje;
    cin >> valor;
    if (cin.fail()) {
        cin.clear();
        cin.ignore(10000, '\n');
        return false;
    }
    cin.ignore(10000, '\n');
    return true;
}

// ---------- Conexión ----------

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

// Ejecuta una instrucción que no regresa filas (INSERT,
// UPDATE, DELETE). Regresa true si se ejecutó bien.
bool ejecutarSQL(SQLHDBC hdbc, const string& instruccion) {
    SQLHSTMT hstmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hdbc, &hstmt);
    SQLRETURN r = SQLExecDirect(hstmt, (SQLCHAR*)instruccion.c_str(), SQL_NTS);
    SQLFreeHandle(SQL_HANDLE_STMT, hstmt);
    return r == SQL_SUCCESS || r == SQL_SUCCESS_WITH_INFO;
}

// Valida que la clave exista en el catálogo de centros
// antes de guardar, para avisar con un mensaje claro en
// lugar del error de llave foránea.
bool centroExiste(SQLHDBC hdbc, const string& clave) {
    SQLHSTMT hstmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hdbc, &hstmt);
    string consulta = "SELECT ClaveCentro FROM CentrosTrabajo WHERE ClaveCentro = '"
                    + escapar(clave) + "'";
    bool existe = false;
    if (SQLExecDirect(hstmt, (SQLCHAR*)consulta.c_str(), SQL_NTS) == SQL_SUCCESS) {
        existe = (SQLFetch(hstmt) == SQL_SUCCESS);
    }
    SQLFreeHandle(SQL_HANDLE_STMT, hstmt);
    return existe;
}

// Busca el nombre del puesto por su clave. Regresa ""
// si la clave no existe en el catálogo.
string nombrePuesto(SQLHDBC hdbc, int clave) {
    SQLHSTMT hstmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hdbc, &hstmt);
    string consulta = "SELECT NombrePuesto FROM Puestos WHERE ClavePuesto = "
                    + to_string(clave);
    string nombre = "";
    if (SQLExecDirect(hstmt, (SQLCHAR*)consulta.c_str(), SQL_NTS) == SQL_SUCCESS) {
        if (SQLFetch(hstmt) == SQL_SUCCESS) {
            SQLCHAR valor[256];
            SQLLEN indicador = 0;
            SQLGetData(hstmt, 1, SQL_C_CHAR, valor, sizeof(valor), &indicador);
            if (indicador != SQL_NULL_DATA) nombre = (char*)valor;
        }
    }
    SQLFreeHandle(SQL_HANDLE_STMT, hstmt);
    return nombre;
}

// ---------- Clases ----------

// Clase base Empleado: guarda los datos comunes de todos
// los empleados. El RFC se calcula en el constructor, con
// el nombre y la fecha de nacimiento.
class Empleado {
protected:
    int numeroEmpleado = 0;
    string nombre;
    string apellidoPaterno;
    string apellidoMaterno;
    string fechaNacimiento;   // en formato aaaa-mm-dd
    string rfc;
    string claveCentro;
    int clavePuesto = 0;
    bool esDirectivo = false;

    // Calcula el RFC: primera letra y primera vocal del
    // apellido paterno, primera letra del apellido
    // materno, primera letra del nombre y la fecha
    // (aa mm dd). La homoclave la asigna el sistema,
    // por eso al final se pone XXX.
    string calcularRFC() {
        string ap = aMayusculas(apellidoPaterno);
        string am = aMayusculas(apellidoMaterno);
        string no = aMayusculas(nombre);
        string vocal = "X";
        for (size_t i = 1; i < ap.size(); i++) {
            if (string("AEIOU").find(ap[i]) != string::npos) {
                vocal = string(1, ap[i]);
                break;
            }
        }
        return primeraLetra(ap) + vocal + primeraLetra(am) + primeraLetra(no)
             + fechaNacimiento.substr(2, 2) + fechaNacimiento.substr(5, 2)
             + fechaNacimiento.substr(8, 2) + "XXX";
    }

public:
    Empleado(const string& nombre, const string& apellidoPaterno,
             const string& apellidoMaterno, const string& fechaNacimiento,
             const string& claveCentro, int clavePuesto, bool esDirectivo) {
        this->nombre = nombre;
        this->apellidoPaterno = apellidoPaterno;
        this->apellidoMaterno = apellidoMaterno;
        this->fechaNacimiento = fechaNacimiento;
        this->claveCentro = claveCentro;
        this->clavePuesto = clavePuesto;
        this->esDirectivo = esDirectivo;
        this->rfc = calcularRFC();
    }
    virtual ~Empleado() {}

    string getRFC() { return rfc; }
    int getNumeroEmpleado() { return numeroEmpleado; }

    // Guarda el empleado en la tabla Empleados. El OUTPUT
    // regresa el número que generó el IDENTITY, sin tener
    // que hacer otra consulta. Es virtual para que
    // Directivo pueda redefinirlo.
    virtual bool guardar(SQLHDBC hdbc) {
        string insert = "INSERT INTO Empleados (Nombre, ApellidoPaterno, "
                        "ApellidoMaterno, FechaNacimiento, RFC, ClaveCentro, "
                        "ClavePuesto, EsDirectivo) "
                        "OUTPUT INSERTED.NumeroEmpleado VALUES ('"
                      + escapar(nombre) + "', '" + escapar(apellidoPaterno) + "', '"
                      + escapar(apellidoMaterno) + "', '" + fechaNacimiento + "', '"
                      + rfc + "', '" + escapar(claveCentro) + "', "
                      + to_string(clavePuesto) + ", " + (esDirectivo ? "1" : "0") + ")";
        SQLHSTMT hstmt;
        SQLAllocHandle(SQL_HANDLE_STMT, hdbc, &hstmt);
        bool ok = false;
        if (SQLExecDirect(hstmt, (SQLCHAR*)insert.c_str(), SQL_NTS) == SQL_SUCCESS) {
            if (SQLFetch(hstmt) == SQL_SUCCESS) {
                SQLLEN indicador = 0;
                SQLGetData(hstmt, 1, SQL_C_LONG, &numeroEmpleado, 0, &indicador);
                ok = true;
            }
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hstmt);
        return ok;
    }
};

// Clase derivada Directivo: hereda los datos de Empleado
// y agrega el centro que supervisa y la prestación de
// combustible.
class Directivo : public Empleado {
    string numeroCentroSupervisa;
    bool prestacionCombustible = false;

public:
    Directivo(const string& nombre, const string& apellidoPaterno,
              const string& apellidoMaterno, const string& fechaNacimiento,
              const string& claveCentro, int clavePuesto,
              const string& numeroCentroSupervisa, bool prestacionCombustible)
        : Empleado(nombre, apellidoPaterno, apellidoMaterno, fechaNacimiento,
                   claveCentro, clavePuesto, true) {
        this->numeroCentroSupervisa = numeroCentroSupervisa;
        this->prestacionCombustible = prestacionCombustible;
    }

    // Primero guarda en Empleados, porque el número
    // generado es la llave foránea de Directivos, y
    // después guarda en Directivos.
    bool guardar(SQLHDBC hdbc) override {
        if (!Empleado::guardar(hdbc)) return false;
        string insert = "INSERT INTO Directivos (NumeroEmpleado, "
                        "NumeroCentroSupervisa, PrestacionCombustible) VALUES ("
                      + to_string(numeroEmpleado) + ", '"
                      + escapar(numeroCentroSupervisa) + "', "
                      + (prestacionCombustible ? "1" : "0") + ")";
        return ejecutarSQL(hdbc, insert);
    }
};

// ---------- Captura ----------

// Captura los datos de un empleado nuevo por consola,
// valida el centro y el puesto contra los catálogos y
// lo guarda en la base.
void capturarEmpleado(SQLHDBC hdbc) {
    cout << "\nCaptura de empleado\n";
    string nombre = leerTexto("Nombre: ");
    string apellidoPaterno = leerTexto("Apellido paterno: ");
    string apellidoMaterno = leerTexto("Apellido materno: ");
    string fecha = leerTexto("Fecha de nacimiento (aaaa-mm-dd): ");
    if (fecha.size() != 10) {
        cout << "La fecha debe escribirse como aaaa-mm-dd. Captura cancelada.\n";
        return;
    }
    string claveCentro = leerTexto("Clave del centro de trabajo: ");
    if (!centroExiste(hdbc, claveCentro)) {
        cout << "La clave no existe en el catalogo de centros. Captura cancelada.\n";
        return;
    }
    int clavePuesto = 0;
    if (!leerEntero("Clave del puesto: ", clavePuesto)) {
        cout << "La clave del puesto debe ser un numero. Captura cancelada.\n";
        return;
    }
    string puesto = nombrePuesto(hdbc, clavePuesto);
    if (puesto.empty()) {
        cout << "La clave no existe en el catalogo de puestos. Captura cancelada.\n";
        return;
    }
    cout << "Puesto: " << puesto << "\n";
    int directivo = 0;
    if (!leerEntero("Es directivo (1 = si, 0 = no): ", directivo)) {
        cout << "Captura cancelada.\n";
        return;
    }

    unique_ptr<Empleado> empleado;
    if (directivo == 1) {
        string centroSupervisa = leerTexto("Clave del centro que supervisa: ");
        if (!centroExiste(hdbc, centroSupervisa)) {
            cout << "La clave no existe en el catalogo de centros. Captura cancelada.\n";
            return;
        }
        int combustible = 0;
        if (!leerEntero("Prestacion de combustible (1 = si, 0 = no): ", combustible)) {
            cout << "Captura cancelada.\n";
            return;
        }
        empleado = make_unique<Directivo>(nombre, apellidoPaterno, apellidoMaterno,
                                          fecha, claveCentro, clavePuesto,
                                          centroSupervisa, combustible == 1);
    } else {
        empleado = make_unique<Empleado>(nombre, apellidoPaterno, apellidoMaterno,
                                         fecha, claveCentro, clavePuesto, false);
    }

    cout << "RFC calculado: " << empleado->getRFC() << "\n";
    if (empleado->guardar(hdbc)) {
        cout << "Empleado guardado con el numero " << empleado->getNumeroEmpleado() << ".\n";
    } else {
        cout << "No se pudo guardar el empleado.\n";
    }
}

// ---------- Impresión de tablas y reporte ----------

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
// Devuelve el número de filas que trajo la consulta.
int imprimirTabla(SQLHDBC hdbc, const string& titulo, const string& consulta) {
    SQLHSTMT hstmt;
    SQLAllocHandle(SQL_HANDLE_STMT, hdbc, &hstmt);

    if (SQLExecDirect(hstmt, (SQLCHAR*)consulta.c_str(), SQL_NTS) != SQL_SUCCESS) {
        cout << "Error al ejecutar la consulta de " << titulo << "\n";
        SQLFreeHandle(SQL_HANDLE_STMT, hstmt);
        return 0;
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
    return (int)filas.size();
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

// Reporte de empleados de la Actividad 3.
// No sale de una sola tabla: se arma con INNER JOIN entre
// Empleados, CentrosTrabajo y Puestos, para mostrar el nombre
// del centro y la descripción del puesto en lugar de las
// claves. Es el mismo reporte de la Actividad 1.
void imprimirReporte(SQLHDBC hdbc) {
    string consulta =
        "SELECT e.NumeroEmpleado, e.Nombre, e.ApellidoPaterno, e.ApellidoMaterno, "
        "CONVERT(VARCHAR(10), e.FechaNacimiento, 103) AS FechaNacimiento, e.RFC, "
        "c.NombreCentro, p.NombrePuesto AS DescripcionPuesto, "
        "CASE WHEN e.EsDirectivo = 1 THEN 'Si' ELSE 'No' END AS EsDirectivo "
        "FROM Empleados e "
        "INNER JOIN CentrosTrabajo c ON e.ClaveCentro = c.ClaveCentro "
        "INNER JOIN Puestos p ON e.ClavePuesto = p.ClavePuesto "
        "ORDER BY e.NumeroEmpleado";
    int total = imprimirTabla(hdbc, "Reporte de empleados", consulta);
    cout << "\nTotal de empleados: " << total << "\n";
}

int main(int argc, char* argv[]) {
    // 1. Se conecta a la base UNI
    SQLHENV henv;
    SQLHDBC hdbc;
    if (!conectar(henv, hdbc)) {
        return 1;
    }

    if (argc > 1) {
        // Con argumento se imprime directo, sin menú:
        //   vacio -> las 4 tablas solo con encabezados (Actividad 2)
        //   datos -> las 4 tablas con datos (Actividad 3)
        mostrarTablas(hdbc, string(argv[1]) == "datos");
    } else {
        // 2. Sin argumento, se muestra el menú, como en la
        //    Tutoría 3: capturar, reporte y tablas.
        int opcion = 0;
        do {
            cout << "\nMenu:\n";
            cout << "1. Capturar empleado\n";
            cout << "2. Mostrar reporte\n";
            cout << "3. Mostrar tablas\n";
            cout << "4. Salir\n";
            if (!leerEntero("Elige una opcion: ", opcion)) {
                opcion = 0;
                continue;
            }
            if (opcion == 1) {
                capturarEmpleado(hdbc);
            } else if (opcion == 2) {
                imprimirReporte(hdbc);
            } else if (opcion == 3) {
                mostrarTablas(hdbc, true);
            }
        } while (opcion != 4);
    }

    // 3. Se cierra la conexión
    SQLDisconnect(hdbc);
    SQLFreeHandle(SQL_HANDLE_DBC, hdbc);
    SQLFreeHandle(SQL_HANDLE_ENV, henv);
    return 0;
}
