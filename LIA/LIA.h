#ifndef LIA_H
#define LIA_H

#include <string>
#include <vector>
#include <stack>
#include <unordered_map>

// ─────────────────────────────────────────────────────────────────────────────
// TOKENS DEL ANALIZADOR LÉXICO
// ─────────────────────────────────────────────────────────────────────────────
enum TokenType
{
    // Tokens generales
    reservada = 100,
    identificador = 101,
    enteros = 102,
    reales = 103,
    notacion_cientifica = 104,
    suma = 105,
    resta = 106,
    multiplicacion = 107,
    division = 108,
    asigna = 109,
    igual = 110,
    menor = 111,
    menorigual = 112,
    mayor = 113,
    mayorigual = 114,
    diferente = 115,
    op_not = 116,
    op_and = 117,
    op_or = 118,
    parentesis_abre = 119,
    parentesis_cierra = 120,
    corchete_abre = 121,
    corchete_cierra = 122,
    punto_coma = 123,
    coma = 124,
    cte_caracter = 125,
    cte_string = 126,
    comentario_linea = 127,
    modulus = 128,
    llave_abre = 129,
    llave_cierra = 130,
    dos_puntos = 131,

    // Palabras reservadas de LIA
    res_class = 132,
    res_endclass = 133,
    res_int = 134,
    res_float = 135,
    res_char = 136,
    res_string = 137,
    res_bool = 138,
    res_if = 139,
    res_else = 140,
    res_do = 141,
    res_while = 142,
    res_input = 143,
    res_output = 144,
    res_def = 145,
    res_dowhile = 146,
    res_break = 147,
    res_loop = 148,

    // Token especial de fin de archivo (usado por el sintáctico)
    token_eof = 149,

    // Errores léxicos
    err_numreal_incompleto = 500,
    err_numreal_exponencial_incompleto = 501,
    err_numreal_exponencial_invalido = 502,
    err_and_incompleto = 503,
    err_or_incompleto = 504,
    err_cte_caracter_vacio = 505,
    err_caracter_no_reconocido = 506,
    err_cte_caracter_incompleto = 507
};

// ─────────────────────────────────────────────────────────────────────────────
// ESTRUCTURA DE TOKEN
// ─────────────────────────────────────────────────────────────────────────────
struct token
{
    TokenType tipo;
    std::string lexema;
    std::string gramema;
    int fila;
    int columna;
};

// ─────────────────────────────────────────────────────────────────────────────
// CONSTANTES DE NO TERMINALES (solo para el sintáctico, internos)
// Van del 201 al 231 para no chocar con los TokenType del léxico
// ─────────────────────────────────────────────────────────────────────────────
const int NT_PROGRAM = 201;
const int NT_DECLARA = 202;
const int NT_DECLARA_P = 203; // DECLARA'
const int NT_ID_P = 204;      // ID'
const int NT_TIPO = 205;
const int NT_ESTATUTOS = 206;
const int NT_ESTATUTOS_P = 207; // ESTATUTOS'
const int NT_EST_ASIG = 208;
const int NT_EST_WRITE = 209;
const int NT_EXPR_P = 210; // EXPR'
const int NT_EST_READ = 211;
const int NT_EST_BREAK = 212;
const int NT_EST_DO = 213;
const int NT_EST_IF = 214;
const int NT_EST_IF_P = 215; // EST_IF'
const int NT_EST_WHILE = 216;
const int NT_EST_LOOP = 217;
const int NT_EXPR = 218;
const int NT_EXPR_PP = 219; // EXPR''
const int NT_EXPR2 = 220;
const int NT_EXPR2_P = 221; // EXPR2'
const int NT_EXPR3 = 222;
const int NT_EXPR3_P = 223; // EXPR3'
const int NT_EXPR4 = 224;
const int NT_EXPR4_P = 225; // EXPR4'
const int NT_EXPR5 = 226;
const int NT_EXPR5_P = 227; // EXPR5'
const int NT_TERM = 228;
const int NT_TERM_P = 229; // TERM'
const int NT_FACT = 230;
const int NT_OPREL = 231;
const int NT_DIM   = 232;  // DIM    -> [ cte_entera ] DIM | ε
const int NT_IDD_P = 233;  // ID' de declaración -> , id DIM ID'd | ε  (separado de NT_ID_P, que usa input)
const int NT_DIM2   = 234; // DIM2   -> [ AS_DIM2_INI EXPR AS_DIM2_CALC ] DIM2' | ε
const int NT_DIM2_P = 235; // DIM2'  -> [ AS_DIM2_SIG EXPR AS_DIM2_CALC ] DIM2' | AS_DIM2_FIN
const int NT_ULTIMO = 235;
// ─────────────────────────────────────────────────────────────────────────────
// ACCIONES SEMÁNTICAS (para traducción y generación de cuádruplos)
// para no colisionar con TokenType ni con los no terminales
// ─────────────────────────────────────────────────────────────────────────────
const int AS_01 = 301;
const int AS_02 = 302;
const int AS_03 = 303;
const int AS_05 = 305;
const int AS_06 = 306;
const int AS_07 = 307;
const int AS_08 = 308;
const int AS_09 = 309;
const int AS_10 = 310;
const int AS_11 = 311;
const int AS_12 = 312;
const int AS_13 = 313;
const int AS_14 = 314;
const int AS_15 = 315;
const int AS_16 = 316;
const int AS_17 = 317;
const int AS_18 = 318;
const int AS_19 = 319;
const int AS_20 = 320;
const int AS_21 = 324; // if: Gotof tras la condición
const int AS_22 = 325; // if: Goto al entrar al else
const int AS_23 = 326; // if: cierre, backpatching final
const int AS_24 = 327; // dowhile: guarda inicio del cuerpo (AS_DO_1)
const int AS_25 = 328; // dowhile: Gotov hacia el inicio  (AS_DO_2)
const int AS_26 = 329; // loop: guarda inicio del cuerpo
const int AS_27 = 330; // loop: Gotof hacia el inicio (repite mientras sea falso)
const int AS_28 = 331; // while: guarda inicio de la condición (dirección de retorno)
const int AS_29 = 332; // while: Gotof tras '{' (pendiente de rellenar)
const int AS_30 = 333; // while: Goto al inicio + backpatching del Gotof tras '}'
const int AS_31 = 334; // break: Goto al final del bloque
const int AS_32 = 335; // dim: al leer '[' crea el NodoDim y lo enlaza
const int AS_33 = 336; // dim: al leer cte_entera valida (>0) y acumula R
const int AS_34 = 337; // dim: al cerrar DIM calcula tamTotal y los m_k
const int AS_DIM2_INI  = 338; // acceso: primer '[' (saca la variable, abre contexto)
const int AS_DIM2_CALC = 339; // acceso: tras cada EXPR de índice (VER, *, +)
const int AS_DIM2_SIG  = 340; // acceso: '[' adicional (avanza de dimensión)
const int AS_DIM2_FIN  = 341; // acceso: cierre (suma base, deja -T)
const int AS_OUT_NL = 342; 

// Última acción semántica válida (auxiliar para el control de la pila sintactica)
//(se actualiza cada que se agregue una accion semantica nueva)
const int AS_ULTIMA = 342;

// Auxiliares de tabla de símbolos
const int AS_DECL_INI = 321;
const int AS_ID = 322;
const int AS_TIPO = 323;

// Símbolo de fondo de pila sintáctica
const int SIMBOLO_EOF = 999;

// Codificación de entradas especiales en pila_saltos
const int SALTO_ERROR = -1;       // condición inválida
const int SALTO_MARCA_CICLO = -2; // marca de inicio de ciclo (while, dowhile, loop)
const int SALTO_BREAK_MAX = -3;   // valores <= -3 son 'break' pendientes: -idx - 2

// ─────────────────────────────────────────────────────────────────────────────
// CÓDIGOS DE CLASES DE OPERANDOS
// ─────────────────────────────────────────────────────────────────────────────
const int CLASE_VARIABLE = 1;
const int CLASE_CONSTANTE = 2;
const int CLASE_TEMPORAL = 3;

// ─────────────────────────────────────────────────────────────────────────────
// CÓDIGOS DE TIPOS DE DATOS SEMÁNTICOS
// ─────────────────────────────────────────────────────────────────────────────
const int TIPO_ERROR = 0;
const int TIPO_INT = 1;
const int TIPO_FLOAT = 2;
const int TIPO_NOTACION = 3;
const int TIPO_CHAR = 4;
const int TIPO_STRING = 5;
const int TIPO_BOOL = 6;

// ─────────────────────────────────────────────────────────────────────────────
// CÓDIGOS DE OPERADORES ESPECIALES
// Los operadores estándar usan su valor de TokenType (suma=105, resta=106, etc.)
// ─────────────────────────────────────────────────────────────────────────────
const int OP_NEG = 155;         // Negación aritmética unaria
const int OP_VER   = 156; // Verificación de límites de arreglos
const int OP_NL    = 157; // Salto de línea al final de output
const int OP_GOTO = 150;        // Salto incondicional
const int OP_GOTOF = 151;       // Salto en falso
const int OP_GOTOV = 152;       // Salto en verdadero
const int OP_IN = 153;          // Lectura (input)
const int OP_OUT = 154;         // Escritura (output)
const int OP_FONDO_FALSO = 901; // Marca de paréntesis '('

// Base de numeración de cuádruplos (1-based para saltos)
const int BASE_CUADRUPLOS = 1;

// Centinelas para campos numéricos de Cuadruplo
const int DIR_NINGUNA     = -1; // para dejar campo vacio en un cuadruplo
const int SALTO_PENDIENTE = 0;  // Equivale a "PENDIENTE"

// Bases de direcciones virtuales (evitan colisión entre tablas y temporales)
const int BASE_VAR  = 1000;   // Variables 
const int BASE_CTE  = 10000;  // Constantes
const int BASE_TEMP = 20000;  // Temporales

// Grupos de operadores binarios (tercera dimensión del cubo)
const int GRP_ARIT = 0; // +  -  *
const int GRP_DIV = 1;  // /
const int GRP_MOD = 2;  // %
const int GRP_REL = 3;  // ==  !=  <  <=  >  >=
const int GRP_LOG = 4;  // &&  ||
const int NUM_GRUPOS = 5;

// Operadores unarios (segunda dimensión de la tabla unaria)
const int UN_NOT = 0; // !
const int UN_NEG = 1; // -  (negación aritmética)
const int NUM_UNARIOS = 2;

// Número de tipos de datos (TIPO_ERROR .. TIPO_BOOL)
const int NUM_TIPOS = 7;

//columnas extra de la tabla predictiva
const int COL_CORCHETE_ABRE = 45; // columna de '[' en TABLA
const int COL_CORCHETE_CIERRA = 46; // columna de ']' en TABLA

// ─────────────────────────────────────────────────────────────────────────────
// ESTRUCTURAS DEL ANALIZADOR SEMÁNTICO
// ─────────────────────────────────────────────────────────────────────────────

// Representa un tipo del sistema de tipos de LIA
struct TipoDato
{
    int codigo;
    std::string nombre;
    int tamanoBytes;
};

// Elemento de la pila de operandos
struct Operando
{
    std::string nombre;
    int direccion; // Índice en tabla_simbolos o tabla_constantes; -1 para temporales
    int clase;     // CLASE_VARIABLE, CLASE_CONSTANTE o CLASE_TEMPORAL
};

// Nodo de la tabla global de dimensiones (lista enlazada por índices, base 0)
struct NodoDim
{
    int dim; // Tamaño N de la dimensión
    int m;   // Multiplicador m_k
    int sig; // Índice del siguiente nodo en tabla_dim (-1 si es el último)
};

struct Simbolo
{
    std::string nombre;
    int tipo = 0;
    int direccion = -1;     // Dirección base en memoria virtual (BASE_VAR + ...)
    int apuntadorDim = -1;  // -1 = simple; si no, índice del primer nodo en tabla_dim
    int tamTotal = 1;       // Elementos que ocupa: 1 si es simple, R si es arreglo
};

// Constante registrada en la tabla de constantes
struct Constante
{
    std::string valor;
    int tipo;
    int direccion; // Índice asignado en tabla_constantes
};

// Cuádruplo de código intermedio
struct Cuadruplo
{
    int oper;
    int op1;
    int op2;
    int resultado;
};

// Error semántico detectado durante el análisis
struct ErrorSemantico
{
    int fila;
    int columna;
    std::string mensaje;
};

struct InfoDimAcceso
{
    int idxSimbolo;    // Índice en tabla_simbolos (-1 si hubo error)
    int idxNodoActual; // Índice actual en tabla_dim (-1 si ya excedió)
    int dimActual;     // Contador DIM (1-based)
    int tipoElemento;  // Tipo base del arreglo (TIPO_*)
    bool excedidoReportado = false; // Evita repetir "demasiados índices"
};

// Estado completo del análisis semántico
struct EstadoSemantico
{
    // ── Las 5 Pilas (implementadas con vector para inspección visual en GUI) ──
    std::vector<Operando> pila_operandos;
    std::vector<int> pila_operadores; // Códigos de operador (TokenType, OP_NEG, OP_FONDO_FALSO)
    std::vector<int> pila_tipos;      // Un código de tipo por cada operando
    std::vector<int> pila_saltos;     // Índices de cuádruplos pendientes de rellenar
    std::vector<int> pila_avails;     // Números de temporales libres
    std::vector<InfoDimAcceso> pila_dimensionadas;
    int contadorTemporales;

    // ── Tablas ──
    std::vector<TipoDato> tabla_tipos;
    std::vector<Cuadruplo> tabla_cuadruplos;
    std::vector<Constante> tabla_constantes;
    std::vector<Simbolo> tabla_simbolos; // Variables declaradas
    std::unordered_map<std::string, int> indice_simbolos;
    std::unordered_map<std::string, int> indice_constantes;
    std::vector<NodoDim> tabla_dim;
    int siguienteDirVar;   // próxima dirección libre de variables (inicia en BASE_VAR)

    // ── Errores ──
    std::vector<ErrorSemantico> errores;
};

// ─────────────────────────────────────────────────────────────────────────────
// ERRORES SINTÁCTICOS
// ─────────────────────────────────────────────────────────────────────────────
struct ErrorSintactico
{
    int fila;
    int columna;
    std::string mensaje;
};

// ─────────────────────────────────────────────────────────────────────────────
// ANALIZADOR LÉXICO INCREMENTAL
// Entrega un token por llamada en vez de todos de golpe.
// El estado interno (pos, fila, col, etc.) queda guardado entre llamadas.
// ─────────────────────────────────────────────────────────────────────────────
struct AnalizadorLexicoIncremental
{
    const std::string &codigo;
    size_t pos;
    int fila;
    int col;
    int inicioColumna;
    int estadoActual;
    std::string lexemaActual;

    AnalizadorLexicoIncremental(const std::string &codigo)
        : codigo(codigo), pos(0), fila(1), col(1),
          inicioColumna(1), estadoActual(0), lexemaActual("") {}

    token siguienteToken();
};

// ─────────────────────────────────────────────────────────────────────────────
// ANALIZADOR SINTÁCTICO Y SEMÁNTICO
// ─────────────────────────────────────────────────────────────────────────────
struct AnalizadorSintactico
{
    token preanalisis; // lookahead actual

    std::vector<ErrorSintactico> errores;
    bool exitoso;

    // Estado semántico accesible para la GUI
    EstadoSemantico semantica;
    bool exitosoSemantico;

    // Estado interno para declaraciones y acciones semánticas
    token ultimoConsumido;
    bool enDeclaracion;
    std::vector<Simbolo> variablesPendientes;   
    int idxPendienteActual;                     // variable en construcción (-1 = ninguna)
    int acumuladorR;                            // R = producto de las dimensiones leídas

    // Funciones auxiliares para acciones semánticas
    void ejecutarAccion(int accion);
    void aplicarOperacionBinaria(bool resultadoBooleano);

    // Acciones de negación (2, 3)
    void accion_02();
    void accion_03();

    void accion_19();
    void accion_20();
    void accion_21();
    void accion_22();
    void accion_23();
    void accion_24();
    void accion_25();
    void accion_26();
    void accion_27();
    void accion_28();
    void accion_29();
    void accion_30();
    void accion_31();

    // Acciones de variables dimensionadas (declaracion)
    void accion_32();
    void accion_33();
    void accion_34();
    //Acciones de variables dimensionadas (acceso)
    void accion_dim2_ini();
    void accion_dim2_calc();
    void accion_dim2_sig();
    void accion_dim2_fin();


    void analizar(const std::string &codigo);
};

// ─────────────────────────────────────────────────────────────────────────────
// FUNCIONES PÚBLICAS Y AUXILIARES
// ─────────────────────────────────────────────────────────────────────────────

// Léxico
std::vector<token> AnalizarLexico(const std::string &codigo);

// Control de Estado Semántico
void reiniciarEstadoSemantico(EstadoSemantico &e);
void marcarErrorSemantico(EstadoSemantico &e, int fila, int columna, const std::string &mensaje);

// Manejo de Pilas con protección contra subdesbordamiento (empty stack)
void empujarOperando(EstadoSemantico &e, const Operando &op);
bool sacarOperando(EstadoSemantico &e, Operando &destino);
bool topeOperando(const EstadoSemantico &e, Operando &destino);

void empujarOperador(EstadoSemantico &e, int op);
bool sacarOperador(EstadoSemantico &e, int &destino);
bool topeOperador(const EstadoSemantico &e, int &destino);

void empujarTipo(EstadoSemantico &e, int tipo);
bool sacarTipo(EstadoSemantico &e, int &destino);
bool topeTipo(const EstadoSemantico &e, int &destino);

void empujarSalto(EstadoSemantico &e, int salto);
bool sacarSalto(EstadoSemantico &e, int &destino);
bool topeSalto(const EstadoSemantico &e, int &destino);

// Avail y Temporales
int obtenerTemporal(EstadoSemantico &e);
std::string nombreTemporal(int n);
void regresarTemporal(EstadoSemantico &e, int n);

// Nombres y Conversiones
std::string nombreOperador(int codigo);
std::string nombreTipoDato(int codigo);
int tipoDeToken(int tipoToken);

// Cubo Semántico
int AccionSemantica(int tipo1, int tipo2, int operador);
int AccionSemanticaUnica(int tipo, int operador);

// Tablas de Símbolos y Constantes
int insertarConstante(EstadoSemantico &e, const std::string &lexema, int tipo);
int insertarSimbolo(EstadoSemantico &e, const std::string &nombre, int tipo);
int registrarSimbolo(EstadoSemantico &e, const Simbolo &s);
int buscarSimbolo(const EstadoSemantico &e, const std::string &nombre);

// Generación y Relleno de Cuádruplos 
int generarCuadruplo(EstadoSemantico &e, int oper, int op1, int op2, int resultado);
int siguienteIndiceCuadruplo(const EstadoSemantico &e);
bool rellenarCuadruplo(EstadoSemantico &e, int indiceCuadruplo, int destino);

// Traducción de cuádruplos numéricos a texto para la capa de interfaz
bool esOperadorSalto(int codigo);
std::string traducirOperando(const EstadoSemantico &e, int direccion);
std::string traducirDestinoSalto(int destino);

// Generación de código objeto (.liac)
bool generarArchivoLIAC(const EstadoSemantico &e, const std::string &rutaArchivo);

#endif // LIA_H