-- ============================================================
-- Actividad 1 - Lenguaje de Programación II
-- Empresa UNI: Creación de la base de datos, tablas y datos
-- Alumno: Oscar Ulises Ochoa
-- ============================================================

-- 1. SE CREA LA BASE DE DATOS
CREATE DATABASE UNI;
GO

USE UNI;
GO

-- 2. SE CREA LA TABLA: CentrosTrabajo (catálogo de centros)
CREATE TABLE CentrosTrabajo (
    ClaveCentro   CHAR(6)       NOT NULL PRIMARY KEY,
    NombreCentro  NVARCHAR(100) NOT NULL,  -- nombre completo, como viene en el catálogo
    Ciudad        NVARCHAR(50)  NOT NULL
);
GO

-- 3. SE CREA LA TABLA: Puestos (catálogo de puestos)
CREATE TABLE Puestos (
    ClavePuesto       INT           NOT NULL PRIMARY KEY,
    NombrePuesto      NVARCHAR(50)  NOT NULL,
    DescripcionPuesto NVARCHAR(200) NULL
);
GO

-- 4. SE CREA LA TABLA: Empleados
CREATE TABLE Empleados (
    NumeroEmpleado    INT IDENTITY(1,1) NOT NULL PRIMARY KEY,
    Nombre            NVARCHAR(50)      NOT NULL,
    ApellidoPaterno   NVARCHAR(50)      NOT NULL,
    ApellidoMaterno   NVARCHAR(50)      NOT NULL,
    FechaNacimiento   DATE              NOT NULL,
    RFC               CHAR(13)          NOT NULL,
    ClaveCentro       CHAR(6)           NOT NULL REFERENCES CentrosTrabajo(ClaveCentro),
    ClavePuesto       INT               NOT NULL REFERENCES Puestos(ClavePuesto),
    EsDirectivo       BIT               NOT NULL  -- 1 = directivo, 0 = empleado normal
);
GO

-- 5. SE CREA LA TABLA: Directivos (empleados con datos adicionales)
CREATE TABLE Directivos (
    NumeroEmpleado        INT     NOT NULL PRIMARY KEY REFERENCES Empleados(NumeroEmpleado),
    NumeroCentroSupervisa CHAR(6) NOT NULL REFERENCES CentrosTrabajo(ClaveCentro),
    PrestacionCombustible BIT     NOT NULL  -- 1 = sí tiene, 0 = no
);
GO

-- 6. SE CARGA EL CATÁLOGO DE CENTROS DE TRABAJO 
INSERT INTO CentrosTrabajo (ClaveCentro, NombreCentro, Ciudad) VALUES
('000201', 'Tiendas Ángel Flores Ropa',    'Culiacán'),
('000202', 'Tiendas Ángel Flores Muebles', 'Culiacán'),
('000203', 'Tiendas Ángel Flores Cajas',   'Culiacán'),
('049001', 'La Primavera Ropa',            'Culiacán'),
('049002', 'La Primavera Muebles',         'Culiacán'),
('049003', 'La Primavera Cajas',           'Culiacán');
GO

-- 7. SE CARGA EL CATÁLOGO DE PUESTOS
INSERT INTO Puestos (ClavePuesto, NombrePuesto, DescripcionPuesto) VALUES
(1, 'Vendedor', 'Atención a clientes y venta de productos en el centro de trabajo'),
(2, 'Gerente',  'Responsable de la operación del centro de trabajo');
GO

-- 8. SE CARGA LOS REGISTROS DE EMPLEADOS EN LA TABLA: Empleados (mínimo 5; los dos primeros son de la actividad)
INSERT INTO Empleados
    (Nombre, ApellidoPaterno, ApellidoMaterno, FechaNacimiento, RFC,
     ClaveCentro, ClavePuesto, EsDirectivo)
VALUES
('Jesús',  'Vega',     'Castro',   '1988-03-26', 'VECJ880326XXX',
 '000201', 1, 0),
('José',   'López',    'Pérez',    '1980-01-01', 'LOPJ800101XXX',
 '049003', 2, 1),
('Emily',   'Medina',     'Quiroz', '1995-06-15', 'MEQE950615XXX',
 '049001', 1, 0),
('Marco',   'Palazuelos', 'García', '1992-11-02', 'PAGM921102XXX',
 '000202', 1, 0),
('Alejandra', 'López',    'Téllez', '1990-04-23', 'LOTA900423XXX',
 '049002', 2, 1);
GO

-- 9. SE REGISTRA INFORMACION DE DIRECTIVOS EN LA TABLA: Directivos (solo los empleados con EsDirectivo = 1:
--    José López Pérez quedó como empleado 2 y Alejandra López Téllez como 5)
INSERT INTO Directivos (NumeroEmpleado, NumeroCentroSupervisa, PrestacionCombustible) VALUES
(2, '049003', 1),
(5, '049002', 1);
GO

-- 10. VERIFICACIÓN
SELECT * FROM CentrosTrabajo;
SELECT * FROM Puestos;
-- Empleados se muestra como reporte, con el nombre del centro y del
-- puesto (como el ejemplo de la actividad): las claves se cambian por
-- sus nombres uniendo las tablas con JOIN
SELECT
    e.NumeroEmpleado,
    e.Nombre,
    e.ApellidoPaterno,
    e.ApellidoMaterno,
    CONVERT(VARCHAR(10), e.FechaNacimiento, 103) AS FechaNacimiento,
    e.RFC,
    c.NombreCentro,
    p.NombrePuesto AS DescripcionPuesto,
    CASE WHEN e.EsDirectivo = 1 THEN 'Sí' ELSE 'No' END AS EsDirectivo
FROM Empleados e
INNER JOIN CentrosTrabajo c ON e.ClaveCentro = c.ClaveCentro
INNER JOIN Puestos p        ON e.ClavePuesto = p.ClavePuesto;
SELECT * FROM Directivos;
GO
