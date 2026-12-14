/*
 * Lenguajes y Autómatas 6y
 * Lenguaje LIA — Analizador Léxico + Sintáctico + Semántico
 * Reyes Gutiérrez Diego  23041065
 * Perez Macias Daniel    23041055
 */

#include <iostream>
#include <string>
#include <vector>
#include <stack>
#include <cctype>
#include <unordered_map>
#include <fstream>
#include <climits>
#include "LIA.h"

// ─────────────────────────────────────────────────────────────────────────────
// SECCIÓN 1 — ANALIZADOR LÉXICO
// ─────────────────────────────────────────────────────────────────────────────

// Palabras reservadas
std::unordered_map<std::string, TokenType> palabras_reservadas = {
    {"class",   res_class},   {"endclass", res_endclass},
    {"int",     res_int},     {"float",    res_float},
    {"char",    res_char},    {"string",   res_string},
    {"bool",    res_bool},    {"if",       res_if},
    {"else",    res_else},    {"do",       res_do},
    {"dowhile", res_dowhile}, {"while",    res_while},
    {"input",   res_input},   {"output",   res_output},
    {"def",     res_def},     {"break",    res_break},
    {"loop",    res_loop}
};

// Convierte un carácter a su categoría de columna en la MATRIZ del autómata
int obtenerCategoria(char c)
{
    if (c == 'e' || c == 'E') return 5;
    if (std::islower(c))      return 0;
    if (std::isupper(c))      return 1;
    if (std::isdigit(c))      return 2;
    if (c == '_')  return 3;
    if (c == '.')  return 4;
    if (c == '+')  return 7;
    if (c == '-')  return 8;
    if (c == '*')  return 9;
    if (c == '/')  return 10;
    if (c == '%')  return 11;
    if (c == '=')  return 12;
    if (c == '!')  return 13;
    if (c == '<')  return 14;
    if (c == '>')  return 15;
    if (c == '&')  return 16;
    if (c == '|')  return 17;
    if (c == '\'') return 18;
    if (c == '"')  return 19;
    if (c == '$')  return 20;
    if (c == '\n') return 21;
    if (c == ' ' || c == '\t' || c == '\r') return 23;
    if (c == ')') return 24;
    if (c == '(') return 25;
    if (c == '[') return 26;
    if (c == ']') return 27;
    if (c == '{') return 28;
    if (c == '}') return 29;
    if (c == ';') return 30;
    if (c == ',') return 31;
    if (c == ':') return 32;
    return 33;  // carácter desconocido → error 506
}

const int MATRIZ[20][34] = {
    // Estado 0: inicio / entre tokens
    {1,1,3,506,506,1,506,105,106,107,108,128,9,12,10,11,13,14,15,17,19,0,506,0,120,119,121,122,129,130,123,124,131,506},
    // Estado 1: identificador o palabra reservada (sigue leyendo letras/dígitos)
    {1,1,1,1,101,1,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101,101},
    // Estado 2: dígitos decimales del número real (después del punto)
    {103,103,2,103,103,6,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103,103},
    // Estado 3: primer dígito leído (puede ser entero o inicio de real)
    {102,102,4,102,5,6,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102},
    // Estado 4: entero con múltiples dígitos
    {102,102,4,102,5,6,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102,102},
    // Estado 5: se leyó el punto, esperando dígito decimal (error 500 si no llega)
    {500,500,2,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500,500},
    // Estado 6: se leyó E/e de notación científica (error 502 si no es dígito o signo)
    {502,502,8,502,502,502,502,7,7,502,502,502,502,502,502,502,502,502,502,502,502,502,502,502,502,502,502,502,502,502,502,502,502,502},
    // Estado 7: signo +/- después de E (error 501 si no sigue dígito)
    {501,501,8,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501,501},
    // Estado 8: dígitos del exponente (acepta con retroceso como 104)
    {104,104,8,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104,104},
    // Estado 9: se leyó '=' (puede ser '=' o '==')
    {109,109,109,109,109,109,109,109,109,109,109,109,110,109,109,109,109,109,109,109,109,109,109,109,109,109,109,109,109,109,109,109,109,109},
    // Estado 10: se leyó '<' (puede ser '<' o '<=')
    {111,111,111,111,111,111,111,111,111,111,111,111,112,111,111,111,111,111,111,111,111,111,111,111,111,111,111,111,111,111,111,111,111,111},
    // Estado 11: se leyó '>' (puede ser '>' o '>=')
    {113,113,113,113,113,113,113,113,113,113,113,113,114,113,113,113,113,113,113,113,113,113,113,113,113,113,113,113,113,113,113,113,113,113},
    // Estado 12: se leyó '!' (puede ser '!' o '!=')
    {116,116,116,116,116,116,116,116,116,116,116,116,115,116,116,116,116,116,116,116,116,116,116,116,116,116,116,116,116,116,116,116,116,116},
    // Estado 13: se leyó '&' (espera otro '&' para '&&', error 503 si no)
    {503,503,503,503,503,503,503,503,503,503,503,503,503,503,503,503,117,503,503,503,503,503,503,503,503,503,503,503,503,503,503,503,503,503},
    // Estado 14: se leyó '|' (espera otro '|' para '||', error 504 si no)
    {504,504,504,504,504,504,504,504,504,504,504,504,504,504,504,504,504,118,504,504,504,504,504,504,504,504,504,504,504,504,504,504,504,504},
    // Estado 15: se leyó ' (inicio de constante carácter)
    {16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,16,505,16,16,505,16,16,16,16,16,16,16,16,16,16,16,16},
    // Estado 16: carácter dentro de '', espera cierre con ' (error 507 si no llega)
    {507,507,507,507,507,507,507,507,507,507,507,507,507,507,507,507,507,507,125,507,507,507,507,507,507,507,507,507,507,507,507,507,507,507},
    // Estado 17: se leyó " (inicio de constante string)
    {18,18,18,18,18,18,18,18,18,18,18,18,18,18,18,18,18,18,18,126,18,507,18,18,18,18,18,18,18,18,18,18,18,18},
    // Estado 18: dentro de string, sigue hasta encontrar " o error con \n
    {18,18,18,18,18,18,18,18,18,18,18,18,18,18,18,18,18,18,18,126,18,507,18,18,18,18,18,18,18,18,18,18,18,18},
    // Estado 19: comentario de línea ($), acepta todo hasta \n
    {19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,127,19,19,19,19,19,19,19,19,19,19,19,19}
};

bool requiereRetroceso(int tokenType)
{
    switch (tokenType) {
        case 101: // identificador
        case 102: // enteros
        case 103: // reales
        case 104: // notacion_cientifica
        case 109: // asigna (=)
        case 111: // menor (<)
        case 113: // mayor (>)
        case 116: // op_not (!)
        case 500: // err_numreal_incompleto
        case 501: // err_numreal_exponencial_incompleto
        case 502: // err_numreal_exponencial_invalido
        case 503: // err_and_incompleto
        case 504: // err_or_incompleto
        case 507: // err_cte_caracter_incompleto
            return true;
        default:
            return false;
    }
}

// Motor compartido del autómata: procesa un paso del autómata y devuelve
// el token aceptado (si lo hay) o un token vacío (tipo=reservada) si sigue leyendo.
static void procesarCaracter(
    char c, int& estadoActual, std::string& lexemaActual,
    int& fila, int& col, int& inicioColumna, size_t& pos,
    std::vector<token>* salida,   
    token* tokenSalida,           
    bool& tokenListo)
{
    int categoria      = obtenerCategoria(c);
    int siguienteEstado = MATRIZ[estadoActual][categoria];

    tokenListo = false;

    if (siguienteEstado >= 100) {
        // ── Aceptación ──
        bool retroceso = requiereRetroceso(siguienteEstado);
        bool esError   = (siguienteEstado >= 500);

        if (!retroceso) {
            if (c != '\0' && c != '\n' && c != '\t' && c != '\r')
                lexemaActual += c;
        }

        if (esError) {
            std::cout << "Error Léxico (" << siguienteEstado << ") Fila:"
                      << fila << " Col:" << col << " Char:'"
                      << (c == '\n' ? "\\n" : c == '\0' ? "\\0" : std::string(1, c))
                      << "'\n";
        }

        TokenType tipo = static_cast<TokenType>(siguienteEstado);
        if (tipo == identificador) {
            auto it = palabras_reservadas.find(lexemaActual);
            if (it != palabras_reservadas.end())
                tipo = it->second;
        }

        token t;
        t.tipo    = tipo;
        t.lexema  = lexemaActual;
        t.fila    = fila;
        t.columna = inicioColumna;

        if (salida)      salida->push_back(t);
        if (tokenSalida) *tokenSalida = t;
        tokenListo = true;

        estadoActual = 0;
        lexemaActual = "";

        if (!retroceso) {
            pos++;
            if (c == '\n') { fila++; col = 1; } else { col++; }
            inicioColumna = col;
        } else {
            inicioColumna = col;
        }

    } else if (siguienteEstado == 0) {
        // ── Espacio/salto entre tokens: descartar ──
        pos++;
        if (c == '\n') { fila++; col = 1; } else { col++; }
        inicioColumna = col;

    } else {
        // ── Seguir construyendo el lexema ──
        estadoActual = siguienteEstado;
        if (c != '\0') lexemaActual += c;
        pos++;
        if (c == '\n') { fila++; col = 1; } else { col++; }
    }
}

// ── Análisis léxico completo (devuelve todos los tokens de golpe) ──
std::vector<token> AnalizarLexico(const std::string& codigo)
{
    int estadoActual = 0;
    int fila = 1, col = 1, inicioColumna = 1;
    std::string lexemaActual;
    size_t pos = 0;
    std::vector<token> tokens;

    while (pos <= codigo.length()) {
        char c = (pos < codigo.length()) ? codigo[pos] : '\0';
        if (pos == codigo.length() && estadoActual == 0) break;

        bool listo = false;
        procesarCaracter(c, estadoActual, lexemaActual,
                         fila, col, inicioColumna, pos,
                         &tokens, nullptr, listo);
    }
    return tokens;
}

// ── Léxico incremental: entrega un token por llamada ──
token AnalizadorLexicoIncremental::siguienteToken()
{
    while (pos <= codigo.length()) {
        char c = (pos < codigo.length()) ? codigo[pos] : '\0';

        // Fin de archivo en estado inicial → token EOF
        if (pos == codigo.length() && estadoActual == 0) {
            token eof;
            eof.tipo    = token_eof;
            eof.lexema  = "$";
            eof.fila    = fila;
            eof.columna = col;
            return eof;
        }

        bool listo = false;
        token t;
        procesarCaracter(c, estadoActual, lexemaActual,
                         fila, col, inicioColumna, pos,
                         nullptr, &t, listo);

        if (listo) {
            // Ignorar errores léxicos (ya detectados en el análisis léxico)
            // y también ignorar comentarios (el sintáctico no los necesita)
            if (static_cast<int>(t.tipo) >= 500) continue;
            if (t.tipo == comentario_linea)       continue;
            return t;  // ← aquí se "pausa" el autómata
        }
    }

    // Seguro de fin de archivo
    token eof;
    eof.tipo    = token_eof;
    eof.lexema  = "$";
    eof.fila    = fila;
    eof.columna = col;
    return eof;
}


// ─────────────────────────────────────────────────────────────────────────────
// SECCIÓN 2 — ANALIZADOR SINTÁCTICO Y ACCIONES EN PRODUCCIONES
// ─────────────────────────────────────────────────────────────────────────────

// ── Tabla de producciones con Símbolos de Acción Semántica ──
// Cada entrada es la lista de símbolos que reemplazan al no terminal.
// Índice = número de producción (1 a 68). El índice 0 no se usa.
// Terminales:   usan los valores de TokenType (ej. res_class=132)
// No terminales: usan las constantes NT_x (ej. NT_DECLARA=202)
// Acciones:     usan las constantes AS_x (301 a 323)
// Épsilon (ε):  vector vacío {}

const std::vector<std::vector<int>> PRODUCCIONES = {
    {},  // 0 — no se usa

    // 1.  PROGRAM → class ( id ) { DECLARA ESTATUTOS }
    {132, 119, 101, 120, 129, NT_DECLARA, NT_ESTATUTOS, 130},

    // 2.  DECLARA → DECLARA' DECLARA
    {NT_DECLARA_P, NT_DECLARA},

    // 3.  DECLARA → ε
    {},

    // 4.  DECLARA' → def AS_DECL_INI id AS_ID DIM ID'd : TIPO AS_TIPO ;
    {145, AS_DECL_INI, 101, AS_ID, NT_DIM, NT_IDD_P, 131, NT_TIPO, AS_TIPO, 123},

    // 5.  ID' → , id AS_ID ID'
    {124, 101, AS_ID, NT_ID_P},

    // 6.  ID' → ε
    {},

    // 7.  TIPO → int
    {134},

    // 8.  TIPO → float
    {135},

    // 9.  TIPO → char
    {136},

    // 10. TIPO → bool
    {138},

    // 11. TIPO → string
    {137},

    // 12. ESTATUTOS → ESTATUTOS' ESTATUTOS
    {NT_ESTATUTOS_P, NT_ESTATUTOS},

    // 13. ESTATUTOS → ε
    {},

    // 14. ESTATUTOS' → EST_ASIG
    {NT_EST_ASIG},

    // 15. ESTATUTOS' → EST_IF
    {NT_EST_IF},

    // 16. ESTATUTOS' → EST_WHILE
    {NT_EST_WHILE},

    // 17. ESTATUTOS' → EST_DO
    {NT_EST_DO},

    // 18. ESTATUTOS' → EST_READ  (input)
    {NT_EST_READ},

    // 19. ESTATUTOS' → EST_WRITE (output)
    {NT_EST_WRITE},

    // 20. ESTATUTOS' → EST_LOOP
    {NT_EST_LOOP},

    // 21. ESTATUTOS' → EST_BREAK
    {NT_EST_BREAK},

    // 22. EST_ASIG → id AS_01 DIM2 = EXPR AS_19 ;
    {101, AS_01, NT_DIM2, 109, NT_EXPR, AS_19, 123},

    // 23. EST_WRITE (output) → output ( EXPR EXPR' ) ;
    //     Nota: output es la instrucción de escritura/salida en LIA
    {144, 119, NT_EXPR, AS_20, NT_EXPR_P, 120, AS_OUT_NL,123},

    // 24. EXPR' → , EXPR EXPR'
       {124, NT_EXPR, AS_20, NT_EXPR_P},

    // 25. EXPR' → ε
    {},

    // 26. EST_READ (input) → input ( id AS_ID ID' ) ;
    //     Nota: input es la instrucción de lectura/entrada en LIA
    {143, 119, 101, AS_ID, NT_ID_P, 120, 123},

    // 27. EST_BREAK → break ;
    {147, AS_31, 123},

    // 28. EST_DO → do AS_24 ESTATUTOS dowhile ( EXPR ) AS_25 ;
    {141, AS_24, NT_ESTATUTOS, 146, 119, NT_EXPR, 120, AS_25, 123},

    // 29. EST_IF → if ( EXPR ) AS_21 { ESTATUTOS EST_IF' } AS_23
    {139, 119, NT_EXPR, 120, AS_21, 129, NT_ESTATUTOS, NT_EST_IF_P, 130, AS_23},

    // 30. EST_IF' → else AS_22 ESTATUTOS
    {140, AS_22, NT_ESTATUTOS},

    // 31. EST_IF' → ε
    {},

    // 32. EST_WHILE → while AS_28 ( EXPR ) { AS_29 ESTATUTOS } AS_30
    {142, AS_28, 119, NT_EXPR, 120, 129, AS_29, NT_ESTATUTOS, 130, AS_30},

    // 33. EST_LOOP → loop AS_26 { ESTATUTOS } ( EXPR ) AS_27 ;
    {148, AS_26, 129, NT_ESTATUTOS, 130, 119, NT_EXPR, 120, AS_27, 123},

    // 34. EXPR → EXPR2 EXPR''
    {NT_EXPR2, NT_EXPR_PP},

    // 35. EXPR'' → || AS_17 EXPR2 AS_18 EXPR''
    {118, AS_17, NT_EXPR2, AS_18, NT_EXPR_PP},

    // 36. EXPR'' → ε
    {},

    // 37. EXPR2 → EXPR3 EXPR2'
    {NT_EXPR3, NT_EXPR2_P},

    // 38. EXPR2' → && AS_15 EXPR3 AS_16 EXPR2'
    {117, AS_15, NT_EXPR3, AS_16, NT_EXPR2_P},

    // 39. EXPR2' → ε
    {},

    // 40. EXPR3 → EXPR3' EXPR4 AS_14
    {NT_EXPR3_P, NT_EXPR4, AS_14},

    // 41. EXPR3' → ! AS_13
    {116, AS_13},

    // 42. EXPR3' → ε
    {},

    // 43. EXPR4 → EXPR5 EXPR4'
    {NT_EXPR5, NT_EXPR4_P},

    // 44. EXPR4' → OPREL EXPR5 AS_12
    {NT_OPREL, NT_EXPR5, AS_12},

    // 45. EXPR4' → ε
    {},

    // 46. EXPR5 → TERM EXPR5'
    {NT_TERM, NT_EXPR5_P},

    // 47. EXPR5' → + AS_09 TERM AS_10 EXPR5'
    {105, AS_09, NT_TERM, AS_10, NT_EXPR5_P},

    // 48. EXPR5' → - AS_09 TERM AS_10 EXPR5'
    {106, AS_09, NT_TERM, AS_10, NT_EXPR5_P},

    // 49. EXPR5' → ε
    {},

    // 50. TERM → FACT TERM'
    {NT_FACT, NT_TERM_P},

    // 51. TERM' → * AS_07 FACT AS_08 TERM'
    {107, AS_07, NT_FACT, AS_08, NT_TERM_P},

    // 52. TERM' → / AS_07 FACT AS_08 TERM'
    {108, AS_07, NT_FACT, AS_08, NT_TERM_P},

    // 53. TERM' → % AS_07 FACT AS_08 TERM'
    {128, AS_07, NT_FACT, AS_08, NT_TERM_P},

    // 54. TERM' → ε
    {},

    // 55. FACT → id AS_01 DIM2
    {101, AS_01, NT_DIM2},

    // 56. FACT → cteentera AS_01
    {102, AS_01},

    // 57. FACT → ctereal AS_01
    {103, AS_01},

    // 58. FACT → ctenotacion AS_01
    {104, AS_01},

    // 59. FACT → ctecaracter AS_01
    {125, AS_01},

    // 60. FACT → ctestring AS_01
    {126, AS_01},

    // 61. FACT → ( AS_05 EXPR ) AS_06
    {119, AS_05, NT_EXPR, 120, AS_06},

    // 62. OPREL → == AS_11
    {110, AS_11},

    // 63. OPREL → != AS_11
    {115, AS_11},

    // 64. OPREL → < AS_11
    {111, AS_11},

    // 65. OPREL → <= AS_11
    {112, AS_11},

    // 66. OPREL → > AS_11
    {113, AS_11},

    // 67. OPREL → >= AS_11
    {114, AS_11},

    // 68. FACT → - AS_02 FACT AS_03
    {106, AS_02, NT_FACT, AS_03},

    // 69. DIM → [ AS_32 cte_entera AS_33 ] DIM
    {121, AS_32, 102, AS_33, 122, NT_DIM},

    // 70. DIM → ε  (cierre de dimensiones: AS_34 calcula tamTotal y m_k)
    {AS_34},

    // 71. ID'd → , id AS_ID DIM ID'd
    {124, 101, AS_ID, NT_DIM, NT_IDD_P},

    // 72. ID'd → ε
    {},

    // 73. DIM2 → [ AS_DIM2_INI EXPR AS_DIM2_CALC ] DIM2'
    {121, AS_DIM2_INI, NT_EXPR, AS_DIM2_CALC, 122, NT_DIM2_P},

    // 74. DIM2 → ε
    {},

    // 75. DIM2' → [ AS_DIM2_SIG EXPR AS_DIM2_CALC ] DIM2'
    {121, AS_DIM2_SIG, NT_EXPR, AS_DIM2_CALC, 122, NT_DIM2_P},

    // 76. DIM2' → AS_DIM2_FIN
    {AS_DIM2_FIN}
};

// ── Mapeo de TokenType → columna de la tabla predictiva ──
// Las columnas siguen el orden de la matriz predictiva:
// 0:class  1:def  2:int  3:float  4:char  5:bool  6:string  7:if  8:else
// 9:do  10:dowhile  11:while  12:input  13:output  14:loop  15:break
// 16:id  17:cteentera  18:ctereal  19:ctenotacion  20:ctecaracter  21:ctestring
// 22:+  23:-  24:*  25:/  26:%  27:==  28:!=  29:<  30:<=  31:>  32:>=
// 33:&&  34:||  35:!  36:=  37:(  38:)  39:{  40:}  41:,  42:;  43::  44:$
int tokenAColumna(int tipo) {
    switch (tipo) {
        case 132: return 0;   case 145: return 1;   case 134: return 2;
        case 135: return 3;   case 136: return 4;   case 138: return 5;
        case 137: return 6;   case 139: return 7;   case 140: return 8;
        case 141: return 9;   case 146: return 10;  case 142: return 11;
        case 143: return 12;  case 144: return 13;  case 148: return 14;
        case 147: return 15;  case 101: return 16;  case 102: return 17;
        case 103: return 18;  case 104: return 19;  case 125: return 20;
        case 126: return 21;  case 105: return 22;  case 106: return 23;
        case 107: return 24;  case 108: return 25;  case 128: return 26;
        case 110: return 27;  case 115: return 28;  case 111: return 29;
        case 112: return 30;  case 113: return 31;  case 114: return 32;
        case 117: return 33;  case 118: return 34;  case 116: return 35;
        case 109: return 36;  case 119: return 37;  case 120: return 38;
        case 129: return 39;  case 130: return 40;  case 124: return 41;
        case 123: return 42;  case 131: return 43;  case 149: return 44;
        case 121: return COL_CORCHETE_ABRE;   // '['
        case 122: return COL_CORCHETE_CIERRA; // ']' 
        default:  return -1;
    }
}

// NT_x (201-231) → índice de fila (0-30)
int ntAFila(int nt) { return nt - 201; }

// ── Tabla predictiva [no_terminal][token] = número de producción ──
// -1 = error
// Filas: 0=PROGRAM … 30=OPREL  (misma posición que NT_x - 201)
// Columnas: 0 a 44 según tokenAColumna()
const int TABLA[35][47] = {
    // PROGRAM (0)
    { 1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // DECLARA (1)
    {-1, 2,-1,-1,-1,-1,-1, 3,-1, 3,-1, 3, 3, 3, 3, 3, 3,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1, 3,-1,-1,-1,-1},
    // DECLARA' (2)
    {-1, 4,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // ID' (3)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1, 6,-1,-1, 5,-1, 6,-1},
    // TIPO (4)
    {-1,-1, 7, 8, 9,10,11,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // ESTATUTOS (5)
    {-1,-1,-1,-1,-1,-1,-1,12,13,12,13,12,12,12,12,12,12,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,13,-1,-1,-1,-1},
    // ESTATUTOS' (6)
    {-1,-1,-1,-1,-1,-1,-1,15,-1,17,-1,16,18,19,20,21,14,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // EST_ASIG (7)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,22,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // EST_WRITE (8) — se activa con output (col 13)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,23,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // EXPR' (9)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,25,-1,-1,24,-1,-1,-1},
    // EST_READ (10) — se activa con input (col 12)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,26,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // EST_BREAK (11)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,27,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // EST_DO (12)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,28,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // EST_IF (13)
    {-1,-1,-1,-1,-1,-1,-1,29,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // EST_IF' (14)
    {-1,-1,-1,-1,-1,-1,-1,-1,30,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,31,-1,-1,-1,-1},
    // EST_WHILE (15)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,32,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // EST_LOOP (16)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,33,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // EXPR (17)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,34,34,34,34,34,34,-1,34,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,34,-1,34,-1,-1,-1,-1,-1,-1,-1},
    // EXPR'' (18)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,35,-1,-1,-1,36,-1,-1,36,36,-1,-1,-1,36},
    // EXPR2 (19)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,37,37,37,37,37,37,-1,37,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,37,-1,37,-1,-1,-1,-1,-1,-1,-1},
    // EXPR2' (20)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,38,39,-1,-1,-1,39,-1,-1,39,39,-1,-1,-1,39},
    // EXPR3 (21)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,40,40,40,40,40,40,-1,40,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,40,-1,40,-1,-1,-1,-1,-1,-1,-1},
    // EXPR3' (22)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,42,42,42,42,42,42,-1,42,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,41,-1,42,-1,-1,-1,-1,-1,-1,-1},
    // EXPR4 (23)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,43,43,43,43,43,43,-1,43,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,43,-1,-1,-1,-1,-1,-1,-1},
    // EXPR4' (24)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,44,44,44,44,44,44,45,45,-1,-1,-1,45,-1,-1,45,45,-1,-1,-1,45},
    // EXPR5 (25)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,46,46,46,46,46,46,-1,46,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,46,-1,-1,-1,-1,-1,-1,-1},
    // EXPR5' (26)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,47,48,-1,-1,-1,49,49,49,49,49,49,49,49,-1,-1,-1,49,-1,-1,49,49,-1,-1,-1,49},
    // TERM (27)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,50,50,50,50,50,50,-1,50,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,50,-1,-1,-1,-1,-1,-1,-1},
    // TERM' (28)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,54,54,51,52,53,54,54,54,54,54,54,54,54,-1,-1,-1,54,-1,-1,54,54,-1,-1,-1,54},
    // FACT (29)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,55,56,57,58,59,60,-1,68,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,61,-1,-1,-1,-1,-1,-1,-1},
    // OPREL (30)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,63,64,65,66,67,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    // DIM (31): '[' → 69 | ',' → 70 | ':' → 70
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1, 70,-1,70,-1, 69},
    // ID'd (32): ',' → 71 | ':' → 72
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1, 71,-1,72,-1,-1},
    // DIM2 (33): '[' → 73 | ε (74) con FOLLOW(FACT) ∪ {'='}
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1, -1,-1,74,74,74,74,74,74,74,74,74,74,74,74,74,-1,74,-1,74,-1,-1,74,74,-1,-1,73,74},
    // DIM2' (34): '[' → 75 | ε → 76 (AS_DIM2_FIN)
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1, -1,-1,76,76,76,76,76, 76,76,76,76,76,76,76,76, -1,76,-1,76,-1,-1,76,76,-1,-1,75,76}              
};

// ── Nombre legible de un símbolo (para mensajes de error útiles) ──
std::string nombreSimbolo(int s) {
    switch (s) {
        case 101: return "id";          case 102: return "cteentera";
        case 103: return "ctereal";     case 104: return "ctenotacion";
        case 105: return "+";           case 106: return "-";
        case 107: return "*";           case 108: return "/";
        case 109: return "=";           case 110: return "==";
        case 111: return "<";           case 112: return "<=";
        case 113: return ">";           case 114: return ">=";
        case 115: return "!=";          case 116: return "!";
        case 117: return "&&";          case 118: return "||";
        case 119: return "(";           case 120: return ")";
        case 121: return "[";           case 122: return "]";
        case 123: return ";";           case 124: return ",";
        case 125: return "ctecaracter"; case 126: return "ctestring";
        case 128: return "%";           case 129: return "{";
        case 130: return "}";           case 131: return ":";
        case 132: return "class";       case 133: return "endclass";
        case 134: return "int";         case 135: return "float";
        case 136: return "char";        case 137: return "string";
        case 138: return "bool";        case 139: return "if";
        case 140: return "else";        case 141: return "do";
        case 142: return "while";       case 143: return "input";
        case 144: return "output";      case 145: return "def";
        case 146: return "dowhile";     case 147: return "break";
        case 148: return "loop";        case 149: return "$";
        case NT_PROGRAM:     return "PROGRAM";
        case NT_DECLARA:     return "DECLARA";
        case NT_DECLARA_P:   return "DECLARA'";
        case NT_ID_P:        return "ID'";
        case NT_TIPO:        return "TIPO";
        case NT_ESTATUTOS:   return "ESTATUTOS";
        case NT_ESTATUTOS_P: return "ESTATUTOS'";
        case NT_EST_ASIG:    return "EST_ASIG";
        case NT_EST_WRITE:   return "EST_WRITE (output)";
        case NT_EXPR_P:      return "EXPR'";
        case NT_EST_READ:    return "EST_READ (input)";
        case NT_EST_BREAK:   return "EST_BREAK";
        case NT_EST_DO:      return "EST_DO";
        case NT_EST_IF:      return "EST_IF";
        case NT_EST_IF_P:    return "EST_IF'";
        case NT_EST_WHILE:   return "EST_WHILE";
        case NT_EST_LOOP:    return "EST_LOOP";
        case NT_EXPR:        return "EXPR";
        case NT_EXPR_PP:     return "EXPR''";
        case NT_EXPR2:       return "EXPR2";
        case NT_EXPR2_P:     return "EXPR2'";
        case NT_EXPR3:       return "EXPR3";
        case NT_EXPR3_P:     return "EXPR3'";
        case NT_EXPR4:       return "EXPR4";
        case NT_EXPR4_P:     return "EXPR4'";
        case NT_EXPR5:       return "EXPR5";
        case NT_EXPR5_P:     return "EXPR5'";
        case NT_TERM:        return "TERM";
        case NT_TERM_P:      return "TERM'";
        case NT_FACT:        return "FACT";
        case NT_OPREL:       return "OPREL";
        case NT_DIM:         return "DIM";
        case NT_IDD_P:       return "ID'd";
        case NT_DIM2:        return "DIM2";
        case NT_DIM2_P:      return "DIM2'";
        case AS_01:          return "AS_01";
        case AS_02:          return "AS_02";
        case AS_03:          return "AS_03";
        case AS_05:          return "AS_05";
        case AS_06:          return "AS_06";
        case AS_07:          return "AS_07";
        case AS_08:          return "AS_08";
        case AS_09:          return "AS_09";
        case AS_10:          return "AS_10";
        case AS_11:          return "AS_11";
        case AS_12:          return "AS_12";
        case AS_13:          return "AS_13";
        case AS_14:          return "AS_14";
        case AS_15:          return "AS_15";
        case AS_16:          return "AS_16";
        case AS_17:          return "AS_17";
        case AS_18:          return "AS_18";
        case AS_19:          return "AS_19";
        case AS_20:          return "AS_20";
        case AS_21:          return "AS_21";
        case AS_22:          return "AS_22"; 
        case AS_23:          return "AS_23";
        case AS_24:          return "AS_24";
        case AS_25:          return "AS_25";
        case AS_26:          return "AS_26";
        case AS_27:          return "AS_27";
        case AS_28:          return "AS_28";
        case AS_29:          return "AS_29";
        case AS_30:          return "AS_30";
        case AS_31:          return "AS_31";
        case AS_32:          return "AS_32";
        case AS_33:          return "AS_33";
        case AS_34:          return "AS_34";
        case AS_DIM2_INI:    return "AS_DIM2_INI";
        case AS_DIM2_CALC:   return "AS_DIM2_CALC";
        case AS_DIM2_SIG:    return "AS_DIM2_SIG";
        case AS_DIM2_FIN:    return "AS_DIM2_FIN";
        case AS_DECL_INI:    return "AS_DECL_INI";
        case AS_ID:          return "AS_ID";
        case AS_TIPO:        return "AS_TIPO";
        case OP_NEG:         return "NEG";
        case OP_VER:         return "VER";
        case OP_FONDO_FALSO: return "(";
        case SIMBOLO_EOF:    return "$";
        default: return "?(" + std::to_string(s) + ")";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// SECCIÓN 3 — INFRAESTRUCTURA DEL ANALIZADOR SEMÁNTICO
// ─────────────────────────────────────────────────────────────────────────────

// ── Control del Estado Semántico ──
void reiniciarEstadoSemantico(EstadoSemantico& e)
{
    // Limpieza de pilas
    e.pila_operandos.clear();
    e.pila_operadores.clear();
    e.pila_tipos.clear();
    e.pila_saltos.clear();
    e.pila_avails.clear();
    e.pila_dimensionadas.clear();
    e.contadorTemporales = 0;

    // Limpieza de tablas e índices
    e.tabla_tipos.clear();
    e.tabla_cuadruplos.clear();
    e.tabla_constantes.clear();
    e.tabla_simbolos.clear();
    e.indice_simbolos.clear();
    e.indice_constantes.clear();
    e.errores.clear();
    e.tabla_dim.clear();
    e.siguienteDirVar = BASE_VAR;

    // Carga inicial del catálogo de tipos del lenguaje LIA
    e.tabla_tipos.push_back({TIPO_ERROR,    "error",    0});
    e.tabla_tipos.push_back({TIPO_INT,      "int",      4});
    e.tabla_tipos.push_back({TIPO_FLOAT,    "float",    4});
    e.tabla_tipos.push_back({TIPO_NOTACION, "notacion", 8});
    e.tabla_tipos.push_back({TIPO_CHAR,     "char",     1});
    e.tabla_tipos.push_back({TIPO_STRING,   "string",   8});
    e.tabla_tipos.push_back({TIPO_BOOL,     "bool",     1});
}

void marcarErrorSemantico(EstadoSemantico& e, int fila, int columna, const std::string& mensaje)
{
    ErrorSemantico err;
    err.fila    = fila;
    err.columna = columna;
    err.mensaje = mensaje;
    e.errores.push_back(err);
}

// ── Funciones de las 5 Pilas (con guarda contra subdesbordamiento) ──

// Pila de Operandos
void empujarOperando(EstadoSemantico& e, const Operando& op)
{
    e.pila_operandos.push_back(op);
}

bool sacarOperando(EstadoSemantico& e, Operando& destino)
{
    if (e.pila_operandos.empty()) {
        marcarErrorSemantico(e, 0, 0, "pila vacía: operandos");
        return false;
    }
    destino = e.pila_operandos.back();
    e.pila_operandos.pop_back();
    return true;
}

bool topeOperando(const EstadoSemantico& e, Operando& destino)
{
    if (e.pila_operandos.empty()) {
        return false;
    }
    destino = e.pila_operandos.back();
    return true;
}

// Pila de Operadores
void empujarOperador(EstadoSemantico& e, int op)
{
    e.pila_operadores.push_back(op);
}

bool sacarOperador(EstadoSemantico& e, int& destino)
{
    if (e.pila_operadores.empty()) {
        marcarErrorSemantico(e, 0, 0, "pila vacía: operadores");
        return false;
    }
    destino = e.pila_operadores.back();
    e.pila_operadores.pop_back();
    return true;
}

bool topeOperador(const EstadoSemantico& e, int& destino)
{
    if (e.pila_operadores.empty()) {
        return false;
    }
    destino = e.pila_operadores.back();
    return true;
}

// Pila de Tipos
void empujarTipo(EstadoSemantico& e, int tipo)
{
    e.pila_tipos.push_back(tipo);
}

bool sacarTipo(EstadoSemantico& e, int& destino)
{
    if (e.pila_tipos.empty()) {
        marcarErrorSemantico(e, 0, 0, "pila vacía: tipos");
        return false;
    }
    destino = e.pila_tipos.back();
    e.pila_tipos.pop_back();
    return true;
}

bool topeTipo(const EstadoSemantico& e, int& destino)
{
    if (e.pila_tipos.empty()) {
        return false;
    }
    destino = e.pila_tipos.back();
    return true;
}

// Pila de Saltos
void empujarSalto(EstadoSemantico& e, int salto)
{
    e.pila_saltos.push_back(salto);
}

bool sacarSalto(EstadoSemantico& e, int& destino)
{
    if (e.pila_saltos.empty()) {
        marcarErrorSemantico(e, 0, 0, "pila vacía: saltos");
        return false;
    }
    destino = e.pila_saltos.back();
    e.pila_saltos.pop_back();
    return true;
}

bool topeSalto(const EstadoSemantico& e, int& destino)
{
    if (e.pila_saltos.empty()) {
        return false;
    }
    destino = e.pila_saltos.back();
    return true;
}

// ── Control de Temporales (Avail) ──

int obtenerTemporal(EstadoSemantico& e)
{
    // Si hay un temporal libre previamente liberado, reutilizarlo
    if (!e.pila_avails.empty()) {
        int n = e.pila_avails.back();
        e.pila_avails.pop_back();
        return n;
    }
    // Si no hay temporales libres, generar uno nuevo
    e.contadorTemporales++;
    return e.contadorTemporales;
}

std::string nombreTemporal(int n)
{
    return "T" + std::to_string(n);
}

void regresarTemporal(EstadoSemantico& e, int n)
{
    // Prevenir duplicados en la pila de temporales libres
    for (int libre : e.pila_avails) {
        if (libre == n) return;
    }
    e.pila_avails.push_back(n);
}

// ── Nombres y Conversiones de Tipos y Operadores ──
std::string nombreOperador(int codigo)
{
    switch (codigo) {
        case suma:           return "+";
        case resta:          return "-";
        case multiplicacion: return "*";
        case division:       return "/";
        case modulus:        return "%";
        case asigna:         return "=";
        case igual:          return "==";
        case diferente:      return "!=";
        case menor:          return "<";
        case menorigual:     return "<=";
        case mayor:          return ">";
        case mayorigual:     return ">=";
        case op_and:         return "&&";
        case op_or:          return "||";
        case op_not:         return "!";
        case OP_GOTO:        return "Goto";
        case OP_GOTOF:       return "Gotof";
        case OP_GOTOV:       return "Gotov";
        case OP_IN:          return "in";
        case OP_OUT:         return "out";
        case OP_NEG:         return "NEG";
        case OP_VER:         return "VER";
        case OP_NL:          return "newln";
        case OP_FONDO_FALSO: return "(";
        default:             return "?";
    }
}

// mapeo de nombres para los tipos de datos
std::string nombreTipoDato(int codigo)
{
    switch (codigo) {
        case TIPO_ERROR:    return "error";
        case TIPO_INT:      return "int";
        case TIPO_FLOAT:    return "float";
        case TIPO_NOTACION: return "notacion";
        case TIPO_CHAR:     return "char";
        case TIPO_STRING:   return "string";
        case TIPO_BOOL:     return "bool";
        default:            return "desconocido";
    }
}

int tipoDeToken(int tipoToken)
{
    switch (tipoToken) {
        case enteros:             return TIPO_INT;
        case reales:              return TIPO_FLOAT;
        case notacion_cientifica: return TIPO_NOTACION;
        case cte_caracter:        return TIPO_CHAR;
        case cte_string:          return TIPO_STRING;
        case res_int:             return TIPO_INT;
        case res_float:           return TIPO_FLOAT;
        case res_char:            return TIPO_CHAR;
        case res_string:          return TIPO_STRING;
        case res_bool:            return TIPO_BOOL;
        default:                  return TIPO_ERROR;
    }
}
// ── Cubo Semántico ──
#define ERR TIPO_ERROR
#define INT TIPO_INT
#define FLT TIPO_FLOAT
#define NOT TIPO_NOTACION 
#define CHR TIPO_CHAR
#define STR TIPO_STRING
#define BOL TIPO_BOOL

// CUBO[tipo1][tipo2][grupo] = tipo resultado (ERR = error semántico)
//   columnas:  GRP_ARIT (grupo aritmetico)  GRP_DIV(grupo division)  GRP_MOD(modulus)  
//              GRP_REL(relacional)  GRP_LOG(logicos)
const int CUBO[NUM_TIPOS][NUM_TIPOS][NUM_GRUPOS] = {
    // ── op1 = ERR ──
    {
        /* ERR */ { ERR, ERR, ERR, ERR, ERR },
        /* INT */ { ERR, ERR, ERR, ERR, ERR },
        /* FLT */ { ERR, ERR, ERR, ERR, ERR },
        /* NOT */ { ERR, ERR, ERR, ERR, ERR },
        /* CHR */ { ERR, ERR, ERR, ERR, ERR },
        /* STR */ { ERR, ERR, ERR, ERR, ERR },
        /* BOL */ { ERR, ERR, ERR, ERR, ERR },
    },
    // ── op1 = INT ──
    {
        /* ERR */ { ERR, ERR, ERR, ERR, ERR },
        /* INT */ { INT, FLT, INT, BOL, ERR },
        /* FLT */ { FLT, FLT, ERR, BOL, ERR },
        /* NOT */ { FLT, FLT, ERR, BOL, ERR },
        /* CHR */ { ERR, ERR, ERR, ERR, ERR },
        /* STR */ { ERR, ERR, ERR, ERR, ERR },
        /* BOL */ { ERR, ERR, ERR, ERR, ERR },
    },
    // ── op1 = FLT ──
    {
        /* ERR */ { ERR, ERR, ERR, ERR, ERR },
        /* INT */ { FLT, FLT, ERR, BOL, ERR },
        /* FLT */ { FLT, FLT, ERR, BOL, ERR },
        /* NOT */ { FLT, FLT, ERR, BOL, ERR },
        /* CHR */ { ERR, ERR, ERR, ERR, ERR },
        /* STR */ { ERR, ERR, ERR, ERR, ERR },
        /* BOL */ { ERR, ERR, ERR, ERR, ERR },
    },
    // ── op1 = NOT ──
    {
        /* ERR */ { ERR, ERR, ERR, ERR, ERR },
        /* INT */ { FLT, FLT, ERR, BOL, ERR },
        /* FLT */ { FLT, FLT, ERR, BOL, ERR },
        /* NOT */ { FLT, FLT, ERR, BOL, ERR },
        /* CHR */ { ERR, ERR, ERR, ERR, ERR },
        /* STR */ { ERR, ERR, ERR, ERR, ERR },
        /* BOL */ { ERR, ERR, ERR, ERR, ERR },
    },
    // ── op1 = CHR ──
    {
        /* ERR */ { ERR, ERR, ERR, ERR, ERR },
        /* INT */ { ERR, ERR, ERR, ERR, ERR },
        /* FLT */ { ERR, ERR, ERR, ERR, ERR },
        /* NOT */ { ERR, ERR, ERR, ERR, ERR },
        /* CHR */ { ERR, ERR, ERR, BOL, ERR },
        /* STR */ { ERR, ERR, ERR, BOL, ERR },
        /* BOL */ { ERR, ERR, ERR, ERR, ERR },
    },
    // ── op1 = STR ──
    {
        /* ERR */ { ERR, ERR, ERR, ERR, ERR },
        /* INT */ { ERR, ERR, ERR, ERR, ERR },
        /* FLT */ { ERR, ERR, ERR, ERR, ERR },
        /* NOT */ { ERR, ERR, ERR, ERR, ERR },
        /* CHR */ { ERR, ERR, ERR, BOL, ERR },
        /* STR */ { ERR, ERR, ERR, BOL, ERR },
        /* BOL */ { ERR, ERR, ERR, ERR, ERR },
    },
    // ── op1 = BOL ──
    {
        /* ERR */ { ERR, ERR, ERR, ERR, ERR },
        /* INT */ { ERR, ERR, ERR, ERR, ERR },
        /* FLT */ { ERR, ERR, ERR, ERR, ERR },
        /* NOT */ { ERR, ERR, ERR, ERR, ERR },
        /* CHR */ { ERR, ERR, ERR, ERR, ERR },
        /* STR */ { ERR, ERR, ERR, ERR, ERR },
        /* BOL */ { ERR, ERR, ERR, BOL, BOL },
    },
};

// TABLA_UNARIA[tipo][operador] = tipo resultado
//   columnas:  UN_NOT  UN_NEG
const int TABLA_UNARIA[NUM_TIPOS][NUM_UNARIOS] = {
    /* ERR */ { ERR, ERR },
    /* INT */ { ERR, INT },
    /* FLT */ { ERR, FLT },
    /* NOT */ { ERR, NOT },
    /* CHR */ { ERR, ERR },
    /* STR */ { ERR, ERR },
    /* BOL */ { BOL, ERR },
};

#undef ERR
#undef INT
#undef FLT
#undef NOT
#undef CHR
#undef STR
#undef BOL

// Convierte el operador (TokenType) al grupo que se usa en el cubo. -1 = no existe
static int grupoDeOperador(int op)
{
    switch (op) {
        case suma: case resta: case multiplicacion:             return GRP_ARIT;
        case division:                                          return GRP_DIV;
        case modulus:                                           return GRP_MOD;
        case igual: case diferente: case menor: case menorigual:
        case mayor: case mayorigual:                            return GRP_REL;
        case op_and: case op_or:                                return GRP_LOG;
        default:                                                return -1;
    }
}

static bool tipoValido(int t) { return t >= 0 && t < NUM_TIPOS; }

int AccionSemantica(int tipo1, int tipo2, int operador)
{
    int grupo = grupoDeOperador(operador);
    if (grupo == -1 || !tipoValido(tipo1) || !tipoValido(tipo2))
        return TIPO_ERROR;
    return CUBO[tipo1][tipo2][grupo];
}

int AccionSemanticaUnica(int tipo, int operador)
{
    int u;
    if      (operador == op_not) u = UN_NOT;
    else if (operador == OP_NEG) u = UN_NEG;
    else return TIPO_ERROR;

    if (!tipoValido(tipo)) return TIPO_ERROR;
    return TABLA_UNARIA[tipo][u];
}

// ── Tablas de Símbolos y Constantes ──

int insertarConstante(EstadoSemantico& e, const std::string& lexema, int tipo)
{
    std::string clave = std::to_string(tipo) + ":" + lexema;
    auto it = e.indice_constantes.find(clave);
    if (it != e.indice_constantes.end()) {
        return it->second;
    }

    int indice    = static_cast<int>(e.tabla_constantes.size());
    int direccion = BASE_CTE + indice;

    Constante c;
    c.valor     = lexema;
    c.tipo      = tipo;
    c.direccion = direccion;

    e.tabla_constantes.push_back(c);
    e.indice_constantes[clave] = direccion;
    return direccion;
}

int registrarSimbolo(EstadoSemantico& e, const Simbolo& s)
{
    if (e.indice_simbolos.find(s.nombre) != e.indice_simbolos.end()) {
        marcarErrorSemantico(e, 0, 0, "variable ya declarada: " + s.nombre);
        return -1;
    }
    int indice = static_cast<int>(e.tabla_simbolos.size());
    e.tabla_simbolos.push_back(s);
    e.indice_simbolos[s.nombre] = indice;
    return s.direccion;
}

int insertarSimbolo(EstadoSemantico& e, const std::string& nombre, int tipo)
{
    Simbolo s;
    s.nombre       = nombre;
    s.tipo         = tipo;
    s.direccion    = e.siguienteDirVar;
    s.apuntadorDim = -1;
    s.tamTotal     = 1;
    int dir = registrarSimbolo(e, s);
    if (dir != -1) e.siguienteDirVar += 1;
    return dir;
}

int buscarSimbolo(const EstadoSemantico& e, const std::string& nombre)
{
    auto it = e.indice_simbolos.find(nombre);
    if (it != e.indice_simbolos.end()) {
        return it->second;
    }
    return -1;
}

// ── Generación y Relleno de Cuádruplos (Backpatching) ──
int generarCuadruplo(EstadoSemantico& e, int oper, int op1, int op2, int resultado)
{
    Cuadruplo q;
    q.oper      = oper;
    q.op1       = op1;
    q.op2       = op2;
    q.resultado = resultado;
    e.tabla_cuadruplos.push_back(q);
    return static_cast<int>(e.tabla_cuadruplos.size()) - 1 + BASE_CUADRUPLOS;
}

int siguienteIndiceCuadruplo(const EstadoSemantico& e)
{
    return static_cast<int>(e.tabla_cuadruplos.size()) + BASE_CUADRUPLOS;
}

bool rellenarCuadruplo(EstadoSemantico& e, int indiceCuadruplo, int destino)
{
    int vecIdx = indiceCuadruplo - BASE_CUADRUPLOS;
    if (vecIdx < 0 || vecIdx >= static_cast<int>(e.tabla_cuadruplos.size())) {
        marcarErrorSemantico(e, 0, 0, "índice de cuádruplo inválido para rellenar: " + std::to_string(indiceCuadruplo));
        return false;
    }
    e.tabla_cuadruplos[vecIdx].resultado = destino;
    return true;
}

// ── Traducción de cuádruplos numéricos a texto (para la capa de interfaz) ──
bool esOperadorSalto(int codigo)
{
    return codigo == OP_GOTO || codigo == OP_GOTOF || codigo == OP_GOTOV;
}

std::string traducirOperando(const EstadoSemantico& e, int direccion)
{
    if (direccion == DIR_NINGUNA)
        return "--";

    if (direccion <= -BASE_TEMP)
        return "(" + nombreTemporal(-direccion - BASE_TEMP) + ")";

    if (direccion >= BASE_TEMP)
        return nombreTemporal(direccion - BASE_TEMP);

    if (direccion >= BASE_CTE) {
        int idx = direccion - BASE_CTE;
        if (idx >= 0 && idx < static_cast<int>(e.tabla_constantes.size()))
            return e.tabla_constantes[idx].valor;
    }

    if (direccion >= BASE_VAR) {
        for (const Simbolo& s : e.tabla_simbolos) {
            if (direccion >= s.direccion && direccion < s.direccion + s.tamTotal)
                return s.nombre;
        }
    }

    return "?(" + std::to_string(direccion) + ")";
}

std::string traducirDestinoSalto(int destino)
{
    if (destino == SALTO_PENDIENTE) return "PENDIENTE";
    if (destino == DIR_NINGUNA)     return "--";
    return std::to_string(destino);
}

// ── Exportador de código objeto (.liac) ──
bool generarArchivoLIAC(const EstadoSemantico& e, const std::string& rutaArchivo)
{
    std::ofstream out(rutaArchivo);
    if (!out.is_open())
        return false;

    int totalCeldasVars = e.siguienteDirVar - BASE_VAR;
    int totalCtes       = static_cast<int>(e.tabla_constantes.size());
    int totalTemps      = e.contadorTemporales;
    int totalCuads      = static_cast<int>(e.tabla_cuadruplos.size());

    out << "LIAC 1\n";
    out << "MEM " << totalCeldasVars << ' ' << totalCtes << ' '
        << totalTemps << ' ' << totalCuads << '\n';

    out << "VARS " << e.tabla_simbolos.size() << '\n';
    for (const Simbolo& s : e.tabla_simbolos) {
        out << s.direccion << ' ' << s.tipo << ' '
            << s.tamTotal  << ' ' << s.nombre << '\n';
    }

    out << "CTES " << e.tabla_constantes.size() << '\n';
    for (const Constante& c : e.tabla_constantes) {
        out << c.direccion << ' ' << c.tipo << ' ' << c.valor << '\n';
    }

    out << "CUADRUPLOS " << e.tabla_cuadruplos.size() << '\n';
    for (const Cuadruplo& q : e.tabla_cuadruplos) {
        out << q.oper << ' ' << q.op1 << ' '
            << q.op2  << ' ' << q.resultado << '\n';
    }

    return out.good();
}

// Regresa al Avail un operando si era temporal
static void liberarSiTemporal(EstadoSemantico& e, const Operando& op)
{
    if (op.clase != CLASE_TEMPORAL) return;
    if (op.direccion > BASE_TEMP)                 // temporal directo  Tn
        regresarTemporal(e, op.direccion - BASE_TEMP);
    else if (op.direccion <= -BASE_TEMP)          // temporal indirecto (Tn)
        regresarTemporal(e, -op.direccion - BASE_TEMP);
}

// Función unificada para operaciones binarias (Acciones 8, 10, 12, 16, 18)
void AnalizadorSintactico::aplicarOperacionBinaria(bool resultadoBooleano)
{
    if (semantica.pila_tipos.size() < 2 || semantica.pila_operandos.size() < 2 || semantica.pila_operadores.empty()) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: Pilas incompletas para la operacion");
        return;
    }

    int tipo2 = 0;
    sacarTipo(semantica, tipo2);
    Operando op2;
    sacarOperando(semantica, op2);

    int tipo1 = 0;
    sacarTipo(semantica, tipo1);
    Operando op1;
    sacarOperando(semantica, op1);

    int oper = 0;
    sacarOperador(semantica, oper);

    int tipoRes = AccionSemantica(tipo1, tipo2, oper);
    int numTemp = obtenerTemporal(semantica);
    int dirTemp = BASE_TEMP + numTemp;
    std::string nomTemp = nombreTemporal(numTemp);

    if (tipoRes != TIPO_ERROR) {
        if (resultadoBooleano)
            tipoRes = TIPO_BOOL;

        generarCuadruplo(semantica, oper, op1.direccion, op2.direccion, dirTemp);
        empujarOperando(semantica, {nomTemp, dirTemp, CLASE_TEMPORAL});
        empujarTipo(semantica, tipoRes);
    } else {
        if (tipo1 != TIPO_ERROR && tipo2 != TIPO_ERROR) {
            marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna, "Tipos incompatibles");
        }
        generarCuadruplo(semantica, oper, op1.direccion, op2.direccion, dirTemp);
        empujarOperando(semantica, {nomTemp, dirTemp, CLASE_TEMPORAL});
        empujarTipo(semantica, TIPO_ERROR);
    }

    // Regresar al Avail los operandos que eran temporales
    liberarSiTemporal(semantica, op1);
    liberarSiTemporal(semantica, op2);
}

// ASIGNACIÓN:  EST_ASIG → id AS_01 = EXPR AS_19 ;

// ASIGNA_OK[tipo_destino][tipo_expresion] = 1 si se puede asignar, 0 si no.
// Regla: un real acepta un entero, pero un entero NO acepta un real.
//
//        expresión:  ERR INT FLT NOT CHR STR BOL
const int ASIGNA_OK[NUM_TIPOS][NUM_TIPOS] = {
    /* destino ERR */ {0,  0,  0,  0,  0,  0,  0 },
    /* destino INT */ {0,  1,  0,  0,  0,  0,  0 },
    /* destino FLT */ {0,  1,  1,  1,  0,  0,  0 },
    /* destino NOT */ {0,  0,  0,  0,  0,  0,  0 }, 
    /* destino CHR */ {0,  0,  0,  0,  1,  0,  0 },
    /* destino STR */ {0,  0,  0,  0,  0,  1,  0 },
    /* destino BOL */ {0,  0,  0,  0,  0,  0,  1 },
};

static bool asignacionCompatible(int tipoDestino, int tipoExpr)
{
    if (tipoDestino < 0 || tipoDestino >= NUM_TIPOS || tipoExpr < 0 || tipoExpr >= NUM_TIPOS)
        return false;
    return ASIGNA_OK[tipoDestino][tipoExpr] == 1;
}

// ── Soporte de 'break' sobre pila_saltos ──
// break pendiente = -idx - 2  (idx >= 1  →  valor <= -3)
static int  codificarBreak(int idxCuadruplo) { return -idxCuadruplo - 2; }
static int  decodificarBreak(int valor)      { return -valor - 2; }
static bool esSaltoBreak(int valor)          { return valor <= SALTO_BREAK_MAX; }

// Posición del tope de pila_saltos que NO es un break (-1 si no hay)
static int buscarTopeNoBreak(const EstadoSemantico& e)
{
    for (int i = static_cast<int>(e.pila_saltos.size()) - 1; i >= 0; --i)
        if (!esSaltoBreak(e.pila_saltos[i])) return i;
    return -1;
}

// Rellena y saca los breaks que están en el tope de la pila
static void resolverBreaksDelTope(EstadoSemantico& e, int destino)
{
    while (!e.pila_saltos.empty() && esSaltoBreak(e.pila_saltos.back())) {
        rellenarCuadruplo(e, decodificarBreak(e.pila_saltos.back()), destino);
        e.pila_saltos.pop_back();
    }
}

// Cierre común de un ciclo: breaks → destino, saca entradas propias y la marca.
// Llamar DESPUÉS de emitir el salto final del ciclo.
static void cerrarBloqueCiclo(EstadoSemantico& e, int numPropias)
{
    resolverBreaksDelTope(e, siguienteIndiceCuadruplo(e));
    for (int i = 0; i < numPropias && !e.pila_saltos.empty(); ++i)
        e.pila_saltos.pop_back();
    if (!e.pila_saltos.empty() && e.pila_saltos.back() == SALTO_MARCA_CICLO)
        e.pila_saltos.pop_back();
}

//----------------------------------------ACCIONES PARA ESTATUTO IF------------------------------------------------
// AS_21: después de ')' del if → Gotof
void AnalizadorSintactico::accion_21()
    {
        if (semantica.pila_operandos.empty() || semantica.pila_tipos.empty()) {
            marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                "Error semántico interno: pilas vacías en if (AS_21)");
            empujarSalto(semantica, -1);   // centinela para mantener balance
            return;
        }

        // Pop SIEMPRE, antes de validar
        Operando cond;
        sacarOperando(semantica, cond);
        int tipoCond = 0;
        sacarTipo(semantica, tipoCond);

        if (tipoCond == TIPO_ERROR) {
            empujarSalto(semantica, -1);
        } else if (tipoCond != TIPO_BOOL) {
            marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                "Tipo de condicion no valida " + nombreTipoDato(tipoCond));
            empujarSalto(semantica, -1);
        } else {
            int idx = generarCuadruplo(semantica, OP_GOTOF, cond.direccion, DIR_NINGUNA, SALTO_PENDIENTE);
            empujarSalto(semantica, idx);
        }

        liberarSiTemporal(semantica, cond);
    }

    // AS_22: al entrar al else → Goto + rellenar el Gotof
void AnalizadorSintactico::accion_22()
    {
        int p = buscarTopeNoBreak(semantica);
        if (p < 0) {
            marcarErrorSemantico(semantica, 0, 0, "pila vacía: saltos");
            empujarSalto(semantica, SALTO_ERROR);
            return;
        }
        int pendiente = semantica.pila_saltos[p];
        if (pendiente == SALTO_ERROR)          // condición inválida: el -1 se queda en su lugar
            return;

        int idxGoto = generarCuadruplo(semantica, OP_GOTO, DIR_NINGUNA, DIR_NINGUNA, SALTO_PENDIENTE);
        rellenarCuadruplo(semantica, pendiente, siguienteIndiceCuadruplo(semantica));

        semantica.pila_saltos[p] = idxGoto;    // reemplaza en su lugar; los breaks de arriba no se mueven
    }

    // AS_23: fin del if / if-else → rellenar el último pendiente
void AnalizadorSintactico::accion_23()
    {
        int p = buscarTopeNoBreak(semantica);
        if (p < 0) {
            marcarErrorSemantico(semantica, 0, 0, "pila vacía: saltos");
            return;
        }
        int pendiente = semantica.pila_saltos[p];
        semantica.pila_saltos.erase(semantica.pila_saltos.begin() + p);   // los breaks quedan intactos
        if (pendiente == SALTO_ERROR)
            return;

        rellenarCuadruplo(semantica, pendiente, siguienteIndiceCuadruplo(semantica));
    }

//----------------------------------------ACCIONES PARA ESTATUTO DO-WHILE------------------------------------------------
// AS_24: justo después de 'do' → guardar el inicio del cuerpo
void AnalizadorSintactico::accion_24()
{
    empujarSalto(semantica, SALTO_MARCA_CICLO);
    empujarSalto(semantica, siguienteIndiceCuadruplo(semantica));
}

// AS_25: después de ')' del dowhile → Gotov al inicio + cierre (breaks)
void AnalizadorSintactico::accion_25()
{
    int p = buscarTopeNoBreak(semantica);
    bool hayInicio = (p >= 0 && semantica.pila_saltos[p] > 0);
    int dirInicio  = hayInicio ? semantica.pila_saltos[p] : 0;
    if (!hayInicio)
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: no se encontró el inicio del dowhile (AS_25)");

    if (semantica.pila_operandos.empty() || semantica.pila_tipos.empty()) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pilas vacías en dowhile (AS_25)");
    } else {
        Operando cond;
        sacarOperando(semantica, cond);
        int tipoCond = 0;
        sacarTipo(semantica, tipoCond);

        if (tipoCond == TIPO_ERROR) {
            // error ya reportado: sin cascada
        } else if (tipoCond != TIPO_BOOL) {
            marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                 "Tipo de condicion no valida" +
                                 nombreTipoDato(tipoCond));
        } else if (hayInicio) {
           generarCuadruplo(semantica, OP_GOTOV, cond.direccion, DIR_NINGUNA, dirInicio);
        }
        liberarSiTemporal(semantica, cond);
    }

    cerrarBloqueCiclo(semantica, 1);   // breaks → siguiente cuádruplo; saca inicio y marca
}

//----------------------------------------ACCIONES PARA ESTATUTO LOOP------------------------------------------------
// AS_26: justo después de 'loop' → guardar el inicio del cuerpo
void AnalizadorSintactico::accion_26()
{
    empujarSalto(semantica, SALTO_MARCA_CICLO);
    empujarSalto(semantica, siguienteIndiceCuadruplo(semantica));
}

// AS_27: después de ')' del loop → Gotof al inicio + cierre (breaks)
void AnalizadorSintactico::accion_27()
{
    int p = buscarTopeNoBreak(semantica);
    bool hayInicio = (p >= 0 && semantica.pila_saltos[p] > 0);
    int dirInicio  = hayInicio ? semantica.pila_saltos[p] : 0;
    if (!hayInicio)
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: no se encontró el inicio del loop (AS_27)");

    if (semantica.pila_operandos.empty() || semantica.pila_tipos.empty()) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pilas vacías en loop (AS_27)");
    } else {
        Operando cond;
        sacarOperando(semantica, cond);
        int tipoCond = 0;
        sacarTipo(semantica, tipoCond);

        if (tipoCond == TIPO_ERROR) {
            // error ya reportado: sin cascada
        } else if (tipoCond != TIPO_BOOL) {
            marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                 "La condición del loop debe ser de tipo bool, no " +
                                 nombreTipoDato(tipoCond));
        } else if (hayInicio) {
            generarCuadruplo(semantica, OP_GOTOF, cond.direccion, DIR_NINGUNA, dirInicio);
        }
        liberarSiTemporal(semantica, cond);
    }

    cerrarBloqueCiclo(semantica, 1);
}

//----------------------------------------ACCIONES PARA ESTATUTO WHILE------------------------------------------------
// AS_28: justo después de 'while' guardar el inicio de la condición
void AnalizadorSintactico::accion_28()
{
    empujarSalto(semantica, SALTO_MARCA_CICLO);
    empujarSalto(semantica, siguienteIndiceCuadruplo(semantica));
}

// AS_29: después de '{' del while generar goto incondicional pendiente
void AnalizadorSintactico::accion_29()
{
    if (semantica.pila_operandos.empty() || semantica.pila_tipos.empty()) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pilas vacías en while (AS_29)");
        empujarSalto(semantica, -1);   // centinela para que AS_30 siga balanceada
        return;
    }

    // Pop SIEMPRE, antes de validar
    Operando cond;
    sacarOperando(semantica, cond);
    int tipoCond = 0;
    sacarTipo(semantica, tipoCond);

    if (tipoCond == TIPO_ERROR) {
        // error ya reportado antes: sin errores en cascada
        empujarSalto(semantica, -1);
    } else if (tipoCond != TIPO_BOOL) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "La condición del while debe ser de tipo bool, no " +
                             nombreTipoDato(tipoCond));
        empujarSalto(semantica, -1);
    } else {
        int idx = generarCuadruplo(semantica, OP_GOTOF, cond.direccion, DIR_NINGUNA, SALTO_PENDIENTE);
        empujarSalto(semantica, idx);
    }

    liberarSiTemporal(semantica, cond);
}

// AS_30: después de cerrar el while: Goto al inicio, rellenar Gotof y breaks
void AnalizadorSintactico::accion_30()
{
    int p = buscarTopeNoBreak(semantica);          // posición del Gotof pendiente (o -1 de error)
    if (p < 1) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pila_saltos inconsistente en while (AS_30)");
        resolverBreaksDelTope(semantica, siguienteIndiceCuadruplo(semantica));
        return;
    }

    int falso   = semantica.pila_saltos[p];
    int retorno = semantica.pila_saltos[p - 1];

    if (falso != SALTO_ERROR) {
        generarCuadruplo(semantica, OP_GOTO, DIR_NINGUNA, DIR_NINGUNA, retorno);
        rellenarCuadruplo(semantica, falso, siguienteIndiceCuadruplo(semantica));
    }

    cerrarBloqueCiclo(semantica, 2);               // breaks → mismo destino que el Gotof; saca Gotof, inicio y marca
}

//----------------------------------------ACCION PARA ESTATUTO BREAK------------------------------------------------
// AS_31: después de 'break' → Goto pendiente, codificado en pila_saltos
void AnalizadorSintactico::accion_31()
{
    bool dentroDeCiclo = false;
    for (int v : semantica.pila_saltos) {
        if (v == SALTO_MARCA_CICLO) { dentroDeCiclo = true; break; }
    }

    if (!dentroDeCiclo) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "'break' fuera de un ciclo (while, dowhile o loop)");
        return;                                    // no se emite nada: las pilas quedan balanceadas
    }

    int idx = generarCuadruplo(semantica, OP_GOTO, DIR_NINGUNA, DIR_NINGUNA, SALTO_PENDIENTE);
    empujarSalto(semantica, codificarBreak(idx));
}

//----------------------------------------ACCION PARA ESTATUTO READ/INPUT------------------------------------------------
void AnalizadorSintactico::accion_19()
{
    if (semantica.pila_operandos.size() < 2 || semantica.pila_tipos.size() < 2) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pilas insuficientes en asignación (AS_19)");
        return;
    }

    // Se sacan SIEMPRE los dos operandos y los dos tipos, haya error o no,
    // para que las pilas queden balanceadas
    Operando res;
    sacarOperando(semantica, res);
    int tipoRes = 0;
    sacarTipo(semantica, tipoRes);

    Operando destino;
    sacarOperando(semantica, destino);
    int tipoDestino = 0;
    sacarTipo(semantica, tipoDestino);

    if (tipoDestino == TIPO_ERROR || tipoRes == TIPO_ERROR) {

    } else if (asignacionCompatible(tipoDestino, tipoRes)) {
        generarCuadruplo(semantica, asigna, res.direccion, DIR_NINGUNA, destino.direccion);
        } else {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Tipos incompatibles: no se puede asignar " + nombreTipoDato(tipoRes) +
                             " a '" + destino.nombre + "' (" + nombreTipoDato(tipoDestino) + ")");
    }

    liberarSiTemporal(semantica, res);
    liberarSiTemporal(semantica, destino); 
}

//----------------------------------------ACCION PARA ESTATUTO WRITE/OUTPUT------------------------------------------------
void AnalizadorSintactico::accion_20()
{
    if (semantica.pila_operandos.empty() || semantica.pila_tipos.empty()) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pilas vacías en output (AS_20)");
        return;
    }

    Operando res;
    sacarOperando(semantica, res);
    int tipoRes = 0;
    sacarTipo(semantica, tipoRes);

    // Si la expresión ya tenía error, ese error se reportó antes: no se genera el cuádruplo
    if (tipoRes != TIPO_ERROR)
        generarCuadruplo(semantica, OP_OUT, DIR_NINGUNA, DIR_NINGUNA, res.direccion);

    liberarSiTemporal(semantica, res);
}

//----------------------------------------ACCIONES DE NEGACION UNARIA------------------------------------------------
// Acciones (2, 3, 4)
void AnalizadorSintactico::accion_02()
{
    empujarOperador(semantica, OP_NEG);
}

void AnalizadorSintactico::accion_03()
{
    if (semantica.pila_operadores.empty() || semantica.pila_operadores.back() != OP_NEG ||
        semantica.pila_tipos.empty() || semantica.pila_operandos.empty()) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pilas inconsistentes en negación unaria (AS_03)");
        return;
    }
    //se sacan los operandos y tipos de la pila para poder aplicar la negación y evitar desvalances
    int tipo = 0;
    sacarTipo(semantica, tipo);
    Operando op;
    sacarOperando(semantica, op);
    int opNeg = 0;
    sacarOperador(semantica, opNeg);
 
    // El cubo unario decide si el tipo se puede negar (solo int, float, notación)
    int tipoRes = AccionSemanticaUnica(tipo, OP_NEG);
 
    if (tipoRes == TIPO_ERROR) {
        if (tipo != TIPO_ERROR) {
            marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                 "no se puede negar un valor de tipo " + nombreTipoDato(tipo));
        }
        empujarOperando(semantica, op);
        empujarTipo(semantica, TIPO_ERROR);
        return;
    }
 
    if (op.clase == CLASE_CONSTANTE) {
        // -5 es una constante negativa: se registra "-5" en la tabla de constantes.
        // Si ya era negativa (- - 5), se le quita el signo.
        std::string lexema = (op.nombre[0] == '-') ? op.nombre.substr(1)
                                                   : "-" + op.nombre;
        int dir = insertarConstante(semantica, lexema, tipo);
        empujarOperando(semantica, {lexema, dir, CLASE_CONSTANTE});
    } else {
        // Variable o temporal: se genera el cuádruplo (NEG, x, --, Tn)
        int numTemp = obtenerTemporal(semantica);
        int dirTemp = BASE_TEMP + numTemp;
        std::string nomTemp = nombreTemporal(numTemp);
        generarCuadruplo(semantica, OP_NEG, op.direccion, DIR_NINGUNA, dirTemp);

        liberarSiTemporal(semantica, op);
       
        empujarOperando(semantica, {nomTemp, dirTemp, CLASE_TEMPORAL});
    }
    empujarTipo(semantica, tipoRes);
}

//----------------------------------------ACCIONES PARA VARIABLES DIMENSIONADAS------------------------------------------------

// Convierte un lexema de dígitos a int sin excepciones. false si desborda.
static bool lexemaAEntero(const std::string& lex, int& valor)
{
    long long r = 0;
    if (lex.empty()) return false;
    for (char c : lex) {
        if (c < '0' || c > '9') return false;
        r = r * 10 + (c - '0');
        if (r > INT_MAX) return false;
    }
    valor = static_cast<int>(r);
    return true;
}

// AS_32: después de '[' → crea el NodoDim y lo enlaza a la variable actual
void AnalizadorSintactico::accion_32()
{
    if (idxPendienteActual < 0) return;          // variable duplicada: ya se reportó
    Simbolo& v = variablesPendientes[idxPendienteActual];

    int nuevo = static_cast<int>(semantica.tabla_dim.size());
    semantica.tabla_dim.push_back({1, 1, -1});   // dim=1 provisional: evita divisiones entre 0 si la cte es inválida

    if (v.apuntadorDim == -1) {
        v.apuntadorDim = nuevo;                  // primera dimensión
        acumuladorR = 1;
    } else {
        int k = v.apuntadorDim;                  // enlazar al final de la lista
        while (semantica.tabla_dim[k].sig != -1) k = semantica.tabla_dim[k].sig;
        semantica.tabla_dim[k].sig = nuevo;
    }
}

// AS_33: después de cte_entera → valida (> 0) y acumula R
void AnalizadorSintactico::accion_33()
{
    if (idxPendienteActual < 0) return;
    Simbolo& v = variablesPendientes[idxPendienteActual];
    if (v.apuntadorDim == -1) return;

    int k = v.apuntadorDim;                      // último nodo = el recién creado por AS_32
    while (semantica.tabla_dim[k].sig != -1) k = semantica.tabla_dim[k].sig;

    int valor = 0;
    if (!lexemaAEntero(ultimoConsumido.lexema, valor)) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Dimensión fuera de rango en '" + v.nombre + "': " + ultimoConsumido.lexema);
        return;                                  // el nodo conserva dim = 1
    }
    if (valor <= 0) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "La dimensión de '" + v.nombre + "' debe ser un entero mayor a 0, no " +
                             std::to_string(valor));
        return;                                  // el nodo conserva dim = 1
    }
    if (acumuladorR > INT_MAX / valor) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "El arreglo '" + v.nombre + "' es demasiado grande");
        return;
    }

    semantica.tabla_dim[k].dim = valor;
    acumuladorR *= valor;
}

// AS_34: al cerrar DIM (antes de ',' o ':') → tamTotal y multiplicadores m_k
void AnalizadorSintactico::accion_34()
{
    if (idxPendienteActual < 0) return;
    Simbolo& v = variablesPendientes[idxPendienteActual];

    if (v.apuntadorDim != -1) {
        v.tamTotal = acumuladorR;
        int rTemp = acumuladorR;
        for (int k = v.apuntadorDim; k != -1; k = semantica.tabla_dim[k].sig) {
            NodoDim& n = semantica.tabla_dim[k];
            n.m   = rTemp / n.dim;               // n.dim >= 1 siempre
            rTemp = n.m;
        }
    }
    idxPendienteActual = -1;                     // esta variable ya quedó cerrada
}

//----------------------------------------ACCIONES PARA ACCESO A VARIABLES DIMENSIONADAS------------------------------------------------

// Índice en tabla_simbolos del símbolo cuya dirección base es 'dir' (-1 si no existe)
static int buscarSimboloPorDireccion(const EstadoSemantico& e, int dir)
{
    if (dir < BASE_VAR) return -1;
    for (size_t i = 0; i < e.tabla_simbolos.size(); ++i)
        if (e.tabla_simbolos[i].direccion == dir) return static_cast<int>(i);
    return -1;
}

// Pide un temporal y lo devuelve como Operando directo (Tn)
static Operando nuevoTemporalOperando(EstadoSemantico& e)
{
    int n = obtenerTemporal(e);
    return {nombreTemporal(n), BASE_TEMP + n, CLASE_TEMPORAL};
}

// AS_DIM2_INI: primer '[' → saca la variable y abre el contexto de índices
void AnalizadorSintactico::accion_dim2_ini()
{
    if (semantica.pila_operandos.empty() || semantica.pila_tipos.empty()) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pilas vacías al iniciar índices (AS_DIM2_INI)");
        semantica.pila_dimensionadas.push_back({-1, -1, 1, TIPO_ERROR, false});   // centinela: mantiene balance
        empujarOperador(semantica, OP_FONDO_FALSO);
        return;
    }

    Operando var;
    sacarOperando(semantica, var);
    int tipo = 0;
    sacarTipo(semantica, tipo);

    int idxSim  = buscarSimboloPorDireccion(semantica, var.direccion);  // -1 si hubo error previo
    int idxNodo = -1;

    if (idxSim != -1) {
        const Simbolo& s = semantica.tabla_simbolos[idxSim];
        if (s.apuntadorDim == -1) {
            marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                 "la variable '" + s.nombre + "' no es dimensionada y no admite índices");
            idxSim = -1;
        } else {
            idxNodo = s.apuntadorDim;
        }
    }

    semantica.pila_dimensionadas.push_back({idxSim, idxNodo, 1, tipo, false});
    empujarOperador(semantica, OP_FONDO_FALSO);   // aísla los operadores de la expresión del índice
}

// AS_DIM2_CALC: tras cada EXPR de índice → VER, multiplicación por m_k y suma al acumulado
void AnalizadorSintactico::accion_dim2_calc()
{
    if (semantica.pila_operandos.empty() || semantica.pila_tipos.empty() ||
        semantica.pila_dimensionadas.empty()) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pilas vacías en índice (AS_DIM2_CALC)");
        return;
    }

    int tipoIdx = 0;
    sacarTipo(semantica, tipoIdx);
    Operando idx;
    sacarOperando(semantica, idx);

    InfoDimAcceso& info = semantica.pila_dimensionadas.back();

    if (info.idxSimbolo == -1) {                 
        liberarSiTemporal(semantica, idx);
        return;
    }
    if (info.idxNodoActual == -1) {              // más índices que dimensiones
        if (!info.excedidoReportado) {
            marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                 "demasiados índices para '" +
                                 semantica.tabla_simbolos[info.idxSimbolo].nombre + "'");
            info.excedidoReportado = true;
        }
        liberarSiTemporal(semantica, idx);
        return;
    }

    const NodoDim nodo = semantica.tabla_dim[info.idxNodoActual];

    // 1) Verificación de límites [0, dim-1]
    if (tipoIdx == TIPO_INT) {
        int dir0  = insertarConstante(semantica, "0", TIPO_INT);
        int dirLs = insertarConstante(semantica, std::to_string(nodo.dim - 1), TIPO_INT);
        generarCuadruplo(semantica, OP_VER, idx.direccion, dir0, dirLs);
    } else if (tipoIdx != TIPO_ERROR) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "el índice debe ser entero, no " + nombreTipoDato(tipoIdx));
    }

    // 2) DIM < n → idx * m_k
    if (nodo.sig != -1) {
        int dirM = insertarConstante(semantica, std::to_string(nodo.m), TIPO_INT);
        Operando T = nuevoTemporalOperando(semantica);
        generarCuadruplo(semantica, multiplicacion, idx.direccion, dirM, T.direccion);
        liberarSiTemporal(semantica, idx);
        idx = T;
    }

    // 3) DIM > 1 → acumulado + idx
    if (info.dimActual > 1) {
        int tipoAcum = 0;
        sacarTipo(semantica, tipoAcum);
        Operando acum;
        sacarOperando(semantica, acum);

        Operando T = nuevoTemporalOperando(semantica);   // se pide ANTES de liberar: T != acum
        generarCuadruplo(semantica, suma, acum.direccion, idx.direccion, T.direccion);
        liberarSiTemporal(semantica, acum);
        liberarSiTemporal(semantica, idx);
        idx = T;
    }

    empujarTipo(semantica, TIPO_INT);
    empujarOperando(semantica, idx);
}

// AS_DIM2_SIG: '[' adicional → avanza de dimensión (sin otro fondo falso)
void AnalizadorSintactico::accion_dim2_sig()
{
    if (semantica.pila_dimensionadas.empty()) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pila_dimensionadas vacía (AS_DIM2_SIG)");
        return;
    }
    InfoDimAcceso& info = semantica.pila_dimensionadas.back();
    info.dimActual++;
    if (info.idxNodoActual != -1)
        info.idxNodoActual = semantica.tabla_dim[info.idxNodoActual].sig;   // -1 si ya no hay más
}

// AS_DIM2_FIN: cierre del acceso → dirección efectiva = acumulado + base (K = 0)
void AnalizadorSintactico::accion_dim2_fin()
{
    if (semantica.pila_dimensionadas.empty()) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pila_dimensionadas vacía (AS_DIM2_FIN)");
        return;
    }
    InfoDimAcceso info = semantica.pila_dimensionadas.back();
    semantica.pila_dimensionadas.pop_back();

    if (!semantica.pila_operadores.empty() && semantica.pila_operadores.back() == OP_FONDO_FALSO) {
        int opDesc = 0;
        sacarOperador(semantica, opDesc);
    } else {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: no se encontró fondo falso en índices");
    }

    const Operando operandoError = {"?", DIR_NINGUNA, CLASE_VARIABLE};

    if (info.idxSimbolo == -1) {                 // error previo: se propaga sin mensaje
        empujarTipo(semantica, TIPO_ERROR);
        empujarOperando(semantica, operandoError);
        return;
    }

    if (semantica.pila_operandos.empty() || semantica.pila_tipos.empty()) {
        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                             "Error semántico interno: pilas vacías (AS_DIM2_FIN)");
        empujarTipo(semantica, TIPO_ERROR);
        empujarOperando(semantica, operandoError);
        return;
    }

    int tipoAcum = 0;
    sacarTipo(semantica, tipoAcum);
    Operando acum;
    sacarOperando(semantica, acum);

    bool faltan = (info.idxNodoActual != -1 &&
                   semantica.tabla_dim[info.idxNodoActual].sig != -1);

    if (info.idxNodoActual == -1 || faltan) {
        // "demasiados índices" ya se reportó en CALC; "faltan índices" se reporta aquí
        if (faltan)
            marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                 "faltan índices para '" +
                                 semantica.tabla_simbolos[info.idxSimbolo].nombre + "'");
        liberarSiTemporal(semantica, acum);
        empujarTipo(semantica, TIPO_ERROR);
        empujarOperando(semantica, operandoError);
        return;
    }

    int n = obtenerTemporal(semantica);          // se pide ANTES de liberar acum
    int dirTemp = BASE_TEMP + n;
    int dirBaseCte = insertarConstante(semantica,
                                       std::to_string(semantica.tabla_simbolos[info.idxSimbolo].direccion),
                                       TIPO_INT);
    generarCuadruplo(semantica, suma, acum.direccion, dirBaseCte, dirTemp);
    liberarSiTemporal(semantica, acum);

    empujarTipo(semantica, info.tipoElemento);
    empujarOperando(semantica, {"(" + nombreTemporal(n) + ")", -dirTemp, CLASE_TEMPORAL});  // -T
}

// Despachador de acciones semánticas integradas en el flujo LL(1)
void AnalizadorSintactico::ejecutarAccion(int accion)
{
    switch (accion) {
        // Auxiliares de tabla de símbolos
        case AS_DECL_INI:
            enDeclaracion = true;
            variablesPendientes.clear();
            idxPendienteActual = -1;
            acumuladorR = 1;
            break;

        case AS_ID:
            if (enDeclaracion) {
                const std::string& nombre = ultimoConsumido.lexema;
                bool duplicado = (buscarSimbolo(semantica, nombre) != -1);
                for (const Simbolo& p : variablesPendientes)
                    if (p.nombre == nombre) duplicado = true;

                if (duplicado) {
                    marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                         "variable ya declarada: " + nombre);
                    idxPendienteActual = -1;     // sus dimensiones (si las hay) se ignoran
                } else {
                    Simbolo s;
                    s.nombre       = nombre;
                    s.tipo         = TIPO_ERROR; // se asigna en AS_TIPO
                    s.direccion    = DIR_NINGUNA;
                    s.apuntadorDim = -1;
                    s.tamTotal     = 1;
                    variablesPendientes.push_back(s);
                    idxPendienteActual = static_cast<int>(variablesPendientes.size()) - 1;
                    acumuladorR = 1;
                }
            } else {
                int idx = buscarSimbolo(semantica, ultimoConsumido.lexema);
                if (idx == -1) {
                    marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                        "variable no declarada: " + ultimoConsumido.lexema);
                } else {
                    int dirVar = semantica.tabla_simbolos[idx].direccion;
                    generarCuadruplo(semantica, OP_IN, DIR_NINGUNA, DIR_NINGUNA, dirVar);
                }
            }
            break;

        case AS_TIPO: {
            int tipoVar = tipoDeToken(static_cast<int>(ultimoConsumido.tipo));
            for (Simbolo& s : variablesPendientes) {
                s.tipo      = tipoVar;
                s.direccion = semantica.siguienteDirVar;
                if (s.direccion + s.tamTotal > BASE_CTE) {
                    marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                         "Memoria de variables excedida al declarar '" + s.nombre + "'");
                }
                semantica.siguienteDirVar += s.tamTotal;
                registrarSimbolo(semantica, s);
            }
            variablesPendientes.clear();
            idxPendienteActual = -1;
            enDeclaracion = false;
            break;
        }

        // Acción 1: Push operando (variable o constante) y su tipo
        case AS_01: {
            if (ultimoConsumido.tipo == identificador) {
                int idx = buscarSimbolo(semantica, ultimoConsumido.lexema);
                if (idx == -1) {
                    marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                         "variable no declarada: " + ultimoConsumido.lexema);
                    empujarOperando(semantica, {ultimoConsumido.lexema, DIR_NINGUNA, CLASE_VARIABLE});
                    empujarTipo(semantica, TIPO_ERROR);
                } else {
                    const Simbolo& s = semantica.tabla_simbolos[idx];
                    if (s.apuntadorDim != -1 && preanalisis.tipo != corchete_abre) {
                        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                             "variable dimensionada requiere índices: " + s.nombre);
                        empujarOperando(semantica, {s.nombre, DIR_NINGUNA, CLASE_VARIABLE});
                        empujarTipo(semantica, TIPO_ERROR);
                    } else {
                        empujarOperando(semantica, {ultimoConsumido.lexema, s.direccion, CLASE_VARIABLE});
                        empujarTipo(semantica, s.tipo);
                    }
                }
            } else {
                int tipoCte = tipoDeToken(static_cast<int>(ultimoConsumido.tipo));
                int dir = insertarConstante(semantica, ultimoConsumido.lexema, tipoCte);
                empujarOperando(semantica, {ultimoConsumido.lexema, dir, CLASE_CONSTANTE});
                empujarTipo(semantica, tipoCte);
            }
            break;
        }

        // Acciones 2, 3, 4: Negación unaria
        case AS_02: accion_02(); break;
        case AS_03: accion_03(); break;

        case AS_19: accion_19(); break;
        case AS_20: accion_20(); break;
        case AS_21: accion_21(); break;
        case AS_22: accion_22(); break;
        case AS_23: accion_23(); break;
        case AS_24: accion_24(); break;
        case AS_25: accion_25(); break;
        case AS_26: accion_26(); break;
        case AS_27: accion_27(); break;
        case AS_28: accion_28(); break;
        case AS_29: accion_29(); break;
        case AS_30: accion_30(); break;
        case AS_31: accion_31(); break;
        //Acciones de variables dimensionadas
        case AS_32: accion_32(); break;
        case AS_33: accion_33(); break;
        case AS_34: accion_34(); break;
        //Acciones para acceso a variables dimensionadas
        case AS_DIM2_INI:  accion_dim2_ini();  break;
        case AS_DIM2_CALC: accion_dim2_calc(); break;
        case AS_DIM2_SIG:  accion_dim2_sig();  break;
        case AS_DIM2_FIN:  accion_dim2_fin();  break;

        // Acciones 5 y 6: Fondo falso "("
        case AS_05:
            empujarOperador(semantica, OP_FONDO_FALSO);
            break;

        case AS_06:
            if (!semantica.pila_operadores.empty() && semantica.pila_operadores.back() == OP_FONDO_FALSO) {
                int opDesc = 0;
                sacarOperador(semantica, opDesc);
            } else {
                marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                     "Error semántico interno: no se encontró fondo falso '('");
            }
            break;

        // Acciones 7 y 8: Multiplicación / División / Módulo
        case AS_07:
            empujarOperador(semantica, static_cast<int>(ultimoConsumido.tipo));
            break;

        case AS_08:
            if (!semantica.pila_operadores.empty()) {
                int op = semantica.pila_operadores.back();
                if (op == multiplicacion || op == division || op == modulus) {
                    aplicarOperacionBinaria(false);
                }
            }
            break;

        // Acciones 9 y 10: Suma / Resta
        case AS_09:
            empujarOperador(semantica, static_cast<int>(ultimoConsumido.tipo));
            break;

        case AS_10:
            if (!semantica.pila_operadores.empty()) {
                int op = semantica.pila_operadores.back();
                if (op == suma || op == resta) {
                    aplicarOperacionBinaria(false);
                }
            }
            break;

        // Acciones 11 y 12: simbolos de operaciones Relacionales
        case AS_11:
            empujarOperador(semantica, static_cast<int>(ultimoConsumido.tipo));
            break;

        case AS_12:
            if (!semantica.pila_operadores.empty()) {
                int op = semantica.pila_operadores.back();
                if (op == igual || op == diferente || op == menor || op == menorigual || op == mayor || op == mayorigual) {
                    aplicarOperacionBinaria(true);
                }
            }
            break;

        // Acciones 13 y 14: Negación lógica !
        case AS_13:
            empujarOperador(semantica, op_not);
            break;

        case AS_14:
            if (!semantica.pila_operadores.empty() && semantica.pila_operadores.back() == op_not) {
                if (semantica.pila_tipos.empty() || semantica.pila_operandos.empty()) {
                    marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                         "Error semántico interno: pila vacía al aplicar operador not");
                    break;
                }

                int tipo = 0;
                sacarTipo(semantica, tipo);
                Operando id1;
                sacarOperando(semantica, id1);
                int oper = 0;
                sacarOperador(semantica, oper);

                int tipoRes = AccionSemanticaUnica(tipo, op_not);
                int numTemp = obtenerTemporal(semantica);
                int dirTemp = BASE_TEMP + numTemp;
                std::string nomTemp = nombreTemporal(numTemp);

                if (tipoRes != TIPO_ERROR) {
                    generarCuadruplo(semantica, op_not, id1.direccion, DIR_NINGUNA, dirTemp);
                    empujarOperando(semantica, {nomTemp, dirTemp, CLASE_TEMPORAL});
                    empujarTipo(semantica, tipoRes);
                } else {
                    if (tipo != TIPO_ERROR) {
                        marcarErrorSemantico(semantica, ultimoConsumido.fila, ultimoConsumido.columna,
                                            "tipo incompatible con not");
                    }
                    generarCuadruplo(semantica, op_not, id1.direccion, DIR_NINGUNA, dirTemp);
                    empujarOperando(semantica, {nomTemp, dirTemp, CLASE_TEMPORAL});
                    empujarTipo(semantica, TIPO_ERROR);
                }

                liberarSiTemporal(semantica, id1);
            }
            break;

        // Acciones 15 y 16: operacion logica AND &&
        case AS_15:
            empujarOperador(semantica, op_and);
            break;

        case AS_16:
            if (!semantica.pila_operadores.empty() && semantica.pila_operadores.back() == op_and) {
                aplicarOperacionBinaria(true);
            }
            break;

        // Acciones 17 y 18: operacion logica OR ||
        case AS_17:
            empujarOperador(semantica, op_or);
            break;

        case AS_18:
            if (!semantica.pila_operadores.empty() && semantica.pila_operadores.back() == op_or) {
                aplicarOperacionBinaria(true);
            }
            break;
        
        case AS_OUT_NL:
            generarCuadruplo(semantica, OP_NL, DIR_NINGUNA, DIR_NINGUNA, DIR_NINGUNA);
            break;

        default:
            break;
    }
}


// ─────────────────────────────────────────────────────────────────────────────
// SECCIÓN 4 — ALGORITMO PRINCIPAL DEL ANALIZADOR SINTÁCTICO Y SEMÁNTICO (LL1)
// ─────────────────────────────────────────────────────────────────────────────
void AnalizadorSintactico::analizar(const std::string& codigo)
{
    errores.clear();
    exitoso = true;
    exitosoSemantico = true;

    // Inicialización del estado semántico limpio para este análisis
    reiniciarEstadoSemantico(semantica);

    ultimoConsumido = {};
    preanalisis = {};
    enDeclaracion = false;
    variablesPendientes.clear();
    idxPendienteActual = -1;
    acumuladorR = 1;

    AnalizadorLexicoIncremental lexico(codigo);

    // Pila inicial: fondo=EOF, tope=símbolo inicial de la gramática
    std::stack<int> pila;
    pila.push(SIMBOLO_EOF);
    pila.push(NT_PROGRAM);

    preanalisis = lexico.siguienteToken();              
    token& actual = preanalisis;

    while (!pila.empty()) {
        int tope = pila.top();

        // ── Caso 0: fondo de pila ──
        if (tope == SIMBOLO_EOF) {
            if (actual.tipo == token_eof) {
                break;
            } else {
                ErrorSintactico err;
                err.fila    = actual.fila;
                err.columna = actual.columna;
                err.mensaje = "Token inesperado después del fin del programa";
                errores.push_back(err);
                exitoso = false;
                actual = lexico.siguienteToken();
                continue;
            }
        }

        // ── Caso 1: acción semántica (301..AS_ULTIMA) ──
        if (tope >= 301 && tope <= AS_ULTIMA) {
            pila.pop();
            if (exitoso) {
                ejecutarAccion(tope);
            }
            continue;
        }

        // ── Caso 2: terminal ──
                bool esTerminal = (tope < 201 || (tope > NT_ULTIMO && tope < 301) || tope > AS_ULTIMA) && (tope != SIMBOLO_EOF);

        if (esTerminal) {
            if (tope == static_cast<int>(actual.tipo)) {
                // Coinciden → guardar último consumido y avanzar
                ultimoConsumido = actual;
                pila.pop();
                actual = lexico.siguienteToken();
            } else {
                // No coinciden → error
                ErrorSintactico err;
                err.fila    = actual.fila;
                err.columna = actual.columna;
                err.mensaje = "Se esperaba '" + nombreSimbolo(tope) +
                              "' pero se encontró '" + actual.lexema +
                              "' (" + nombreSimbolo(static_cast<int>(actual.tipo)) + ")";
                errores.push_back(err);
                exitoso = false;
                // Recuperación modo pánico: descartar símbolo de la pila
                pila.pop();
            }

        } else if (tope >= 201 && tope <= NT_ULTIMO) {
            int fil = ntAFila(tope);
            int col = tokenAColumna(static_cast<int>(actual.tipo));
            int prod = (col != -1) ? TABLA[fil][col] : -1;

            if (col == COL_CORCHETE_ABRE && fil < ntAFila(NT_DIM))
                prod = -1;

            if (prod > 0) { 
                pila.pop();
                const std::vector<int>& p = PRODUCCIONES[prod];
                for (int i = (int)p.size() - 1; i >= 0; i--)
                    pila.push(p[i]);
            } else {
                // Celda vacía → error
                ErrorSintactico err;
                err.fila    = actual.fila;
                err.columna = actual.columna;
                err.mensaje = "Token inesperado '" + actual.lexema +
                            "' (" + nombreSimbolo(static_cast<int>(actual.tipo)) +
                            ") al analizar " + nombreSimbolo(tope);
                errores.push_back(err);
                exitoso = false;

                if (actual.tipo == token_eof)
                    pila.pop();
                else
                    actual = lexico.siguienteToken();
            }
        }
    }

    exitosoSemantico = semantica.errores.empty();
}