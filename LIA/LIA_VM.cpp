#include "LIA_VM.h"
#include <fstream>
#include <sstream>
#include <cmath>

// ── Utilidades de ValorVM ──

double ValorVM::comoNumero() const
{
    if (tipo == TIPO_INT) return static_cast<double>(entero);
    return real;
}

std::string ValorVM::comoTexto() const
{
    switch (tipo) {
        case TIPO_INT:
            return std::to_string(entero);
        case TIPO_FLOAT:
        case TIPO_NOTACION: {
            std::ostringstream oss;
            oss << real;
            return oss.str();
        }
        case TIPO_CHAR:
            return std::string(1, caracter);
        case TIPO_STRING:
            return cadena;
        case TIPO_BOOL:
            return booleano ? "true" : "false";
        default:
            return "";
    }
}

static bool esNumerico(int tipo)
{
    return tipo == TIPO_INT || tipo == TIPO_FLOAT || tipo == TIPO_NOTACION;
}

static std::string valorComoCadenaComparacion(const ValorVM& v)
{
    if (v.tipo == TIPO_CHAR) return std::string(1, v.caracter);
    return v.cadena;
}

bool MaquinaVirtualLIA::parsearConstante(int tipo, const std::string& texto, ValorVM& destino)
{
    destino = ValorVM{};
    destino.tipo = tipo;

    try {
        switch (tipo) {
            case TIPO_INT:
                destino.entero = std::stoll(texto);
                return true;
            case TIPO_FLOAT:
            case TIPO_NOTACION:
                destino.real = std::stod(texto);
                return true;
            case TIPO_CHAR:
                if (texto.size() >= 3 && texto.front() == '\'' && texto.back() == '\'')
                    destino.caracter = texto[1];
                else if (!texto.empty())
                    destino.caracter = texto[0];
                else
                    destino.caracter = '\0';
                return true;
            case TIPO_STRING:
                if (texto.size() >= 2 && texto.front() == '"' && texto.back() == '"')
                    destino.cadena = texto.substr(1, texto.size() - 2);
                else
                    destino.cadena = texto;
                return true;
            case TIPO_BOOL:
                destino.booleano = (texto == "1" || texto == "true" || texto == "TRUE");
                return true;
            default:
                return false;
        }
    } catch (...) {
        return false;
    }
}

// ── Carga del archivo .liac ──

bool MaquinaVirtualLIA::cargarLIAC(const std::string& rutaArchivo, std::string& error)
{
    memVars.clear();
    memCtes.clear();
    memTemps.clear();
    infoVars.clear();
    cuadruplos.clear();

    std::ifstream in(rutaArchivo);
    if (!in.is_open()) {
        error = "No se pudo abrir el archivo objeto: " + rutaArchivo;
        return false;
    }

    std::string tag;
    int version = 0;
    if (!(in >> tag >> version) || tag != "LIAC" || version != 1) {
        error = "Formato de archivo .liac inválido (se esperaba 'LIAC 1').";
        return false;
    }

    int totalCeldasVars = 0, totalCtes = 0, totalTemps = 0, totalCuads = 0;
    if (!(in >> tag >> totalCeldasVars >> totalCtes >> totalTemps >> totalCuads) || tag != "MEM") {
        error = "Falta el encabezado MEM en el archivo .liac.";
        return false;
    }

    memVars.assign(static_cast<size_t>(totalCeldasVars), ValorVM{});
    memCtes.assign(static_cast<size_t>(totalCtes), ValorVM{});
    memTemps.assign(static_cast<size_t>(totalTemps + 1), ValorVM{}); // 1-based (T1..Tn)

    // Bloque VARS
    int numVars = 0;
    if (!(in >> tag >> numVars) || tag != "VARS") {
        error = "Falta la sección VARS en el archivo .liac.";
        return false;
    }
    for (int i = 0; i < numVars; ++i) {
        InfoVarVM v{};
        if (!(in >> v.direccion >> v.tipo >> v.tamTotal >> v.nombre)) {
            error = "Error leyendo la tabla VARS en la entrada " + std::to_string(i + 1);
            return false;
        }
        infoVars.push_back(v);

        int baseIdx = v.direccion - BASE_VAR;
        for (int k = 0; k < v.tamTotal; ++k) {
            int idx = baseIdx + k;
            if (idx >= 0 && idx < static_cast<int>(memVars.size())) {
                memVars[static_cast<size_t>(idx)].tipo = v.tipo;
            }
        }
    }

    // Bloque CTES
    int numCtes = 0;
    if (!(in >> tag >> numCtes) || tag != "CTES") {
        error = "Falta la sección CTES en el archivo .liac.";
        return false;
    }
    for (int i = 0; i < numCtes; ++i) {
        int dir = 0, tipo = 0;
        if (!(in >> dir >> tipo)) {
            error = "Error leyendo la tabla CTES en la entrada " + std::to_string(i + 1);
            return false;
        }
        // Consumir el espacio separador y leer el resto de la línea (conserva espacios en strings/chars)
        if (in.peek() == ' ') in.get();
        std::string valorRaw;
        std::getline(in, valorRaw);
        if (!valorRaw.empty() && valorRaw.back() == '\r')
            valorRaw.pop_back();

        int idx = dir - BASE_CTE;
        if (idx < 0 || idx >= static_cast<int>(memCtes.size())) {
            error = "Dirección de constante fuera de rango: " + std::to_string(dir);
            return false;
        }
        if (!parsearConstante(tipo, valorRaw, memCtes[static_cast<size_t>(idx)])) {
            error = "Constante inválida en .liac: " + valorRaw;
            return false;
        }
    }

    // Bloque CUADRUPLOS
    int numCuads = 0;
    if (!(in >> tag >> numCuads) || tag != "CUADRUPLOS") {
        error = "Falta la sección CUADRUPLOS en el archivo .liac.";
        return false;
    }
    cuadruplos.reserve(static_cast<size_t>(numCuads));
    for (int i = 0; i < numCuads; ++i) {
        Cuadruplo q{};
        if (!(in >> q.oper >> q.op1 >> q.op2 >> q.resultado)) {
            error = "Error leyendo el cuádruplo #" + std::to_string(i + 1);
            return false;
        }
        cuadruplos.push_back(q);
    }

    return true;
}

// ── Acceso unificado a memoria (directa e indirecta) ──

int MaquinaVirtualLIA::resolverDireccion(int dir, bool& ok, std::string& error) const
{
    ok = true;
    if (dir <= -BASE_TEMP) {
        int idxTemp = (-dir) - BASE_TEMP;
        if (idxTemp < 0 || idxTemp >= static_cast<int>(memTemps.size())) {
            error = "Error en tiempo de ejecución: temporal indirecto fuera de rango (" + std::to_string(dir) + ").";
            ok = false;
            return DIR_NINGUNA;
        }
        return static_cast<int>(memTemps[static_cast<size_t>(idxTemp)].entero);
    }
    return dir;
}

bool MaquinaVirtualLIA::leer(int dir, ValorVM& destino, std::string& error) const
{
    bool ok = true;
    int realDir = resolverDireccion(dir, ok, error);
    if (!ok) return false;

    if (realDir >= BASE_TEMP) {
        int idx = realDir - BASE_TEMP;
        if (idx < 0 || idx >= static_cast<int>(memTemps.size())) {
            error = "Temporal fuera de rango al leer: " + std::to_string(realDir);
            return false;
        }
        destino = memTemps[static_cast<size_t>(idx)];
        return true;
    }
    if (realDir >= BASE_CTE) {
        int idx = realDir - BASE_CTE;
        if (idx < 0 || idx >= static_cast<int>(memCtes.size())) {
            error = "Constante fuera de rango al leer: " + std::to_string(realDir);
            return false;
        }
        destino = memCtes[static_cast<size_t>(idx)];
        return true;
    }
    if (realDir >= BASE_VAR) {
        int idx = realDir - BASE_VAR;
        if (idx < 0 || idx >= static_cast<int>(memVars.size())) {
            error = "Variable fuera de rango al leer: " + std::to_string(realDir);
            return false;
        }
        destino = memVars[static_cast<size_t>(idx)];
        return true;
    }

    error = "Dirección inválida al leer: " + std::to_string(realDir);
    return false;
}

bool MaquinaVirtualLIA::escribir(int dir, const ValorVM& valor, std::string& error)
{
    bool ok = true;
    int realDir = resolverDireccion(dir, ok, error);
    if (!ok) return false;

    if (realDir >= BASE_TEMP) {
        int idx = realDir - BASE_TEMP;
        if (idx < 0 || idx >= static_cast<int>(memTemps.size())) {
            error = "Temporal fuera de rango al escribir: " + std::to_string(realDir);
            return false;
        }
        memTemps[static_cast<size_t>(idx)] = valor;
        return true;
    }
    if (realDir >= BASE_VAR && realDir < BASE_CTE) {
        int idx = realDir - BASE_VAR;
        if (idx < 0 || idx >= static_cast<int>(memVars.size())) {
            error = "Variable fuera de rango al escribir: " + std::to_string(realDir);
            return false;
        }
        ValorVM& celda = memVars[static_cast<size_t>(idx)];
        int tipoDest = celda.tipo;
        celda = valor;
        // Promoción automática int -> float si la variable destino es float
        if (tipoDest == TIPO_FLOAT && valor.tipo == TIPO_INT) {
            celda.tipo = TIPO_FLOAT;
            celda.real = static_cast<double>(valor.entero);
        } else if (tipoDest != TIPO_ERROR) {
            celda.tipo = tipoDest;
        }
        return true;
    }

    error = "No se puede escribir en la dirección: " + std::to_string(realDir);
    return false;
}

std::string MaquinaVirtualLIA::nombreVariablePorDir(int dirReal) const
{
    for (const InfoVarVM& v : infoVars) {
        if (dirReal >= v.direccion && dirReal < v.direccion + v.tamTotal)
            return v.nombre;
    }
    return "var_" + std::to_string(dirReal);
}

int MaquinaVirtualLIA::tipoVariablePorDir(int dirReal) const
{
    int idx = dirReal - BASE_VAR;
    if (idx >= 0 && idx < static_cast<int>(memVars.size()))
        return memVars[static_cast<size_t>(idx)].tipo;
    return TIPO_INT;
}

// ── Ciclo principal Fetch - Decode - Execute ──

bool MaquinaVirtualLIA::ejecutar(std::string& error, int maxPasos)
{
    int ip = BASE_CUADRUPLOS; // 1-based
    int fin = BASE_CUADRUPLOS + static_cast<int>(cuadruplos.size()) - 1;
    int pasos = 0;

    while (ip >= BASE_CUADRUPLOS && ip <= fin) {
        if (++pasos > maxPasos) {
            error = "Ejecución detenida: se excedió el límite de instrucciones (posible ciclo infinito).";
            return false;
        }

        const Cuadruplo& q = cuadruplos[static_cast<size_t>(ip - BASE_CUADRUPLOS)];

        switch (q.oper) {
            // ── Aritméticos binarios ──
            case suma:
            case resta:
            case multiplicacion: {
                ValorVM v1, v2, res;
                if (!leer(q.op1, v1, error) || !leer(q.op2, v2, error)) return false;

                if (v1.tipo == TIPO_INT && v2.tipo == TIPO_INT) {
                    res.tipo = TIPO_INT;
                    if (q.oper == suma)           res.entero = v1.entero + v2.entero;
                    else if (q.oper == resta)     res.entero = v1.entero - v2.entero;
                    else                          res.entero = v1.entero * v2.entero;
                } else {
                    res.tipo = TIPO_FLOAT;
                    double a = v1.comoNumero(), b = v2.comoNumero();
                    if (q.oper == suma)           res.real = a + b;
                    else if (q.oper == resta)     res.real = a - b;
                    else                          res.real = a * b;
                }
                if (!escribir(q.resultado, res, error)) return false;
                ip++;
                break;
            }

            case division: {
                ValorVM v1, v2, res;
                if (!leer(q.op1, v1, error) || !leer(q.op2, v2, error)) return false;
                double b = v2.comoNumero();
                if (b == 0.0) {
                    error = "Error en tiempo de ejecución: división entre cero (cuádruplo #" + std::to_string(ip) + ").";
                    return false;
                }
                res.tipo = TIPO_FLOAT;
                res.real = v1.comoNumero() / b;
                if (!escribir(q.resultado, res, error)) return false;
                ip++;
                break;
            }

            case modulus: {
                ValorVM v1, v2, res;
                if (!leer(q.op1, v1, error) || !leer(q.op2, v2, error)) return false;
                if (v2.entero == 0) {
                    error = "Error en tiempo de ejecución: módulo entre cero (cuádruplo #" + std::to_string(ip) + ").";
                    return false;
                }
                res.tipo = TIPO_INT;
                res.entero = v1.entero % v2.entero;
                if (!escribir(q.resultado, res, error)) return false;
                ip++;
                break;
            }

            // ── Negación aritmética unaria ──
            case OP_NEG: {
                ValorVM v1, res;
                if (!leer(q.op1, v1, error)) return false;
                res = v1;
                if (v1.tipo == TIPO_INT) res.entero = -v1.entero;
                else                     res.real   = -v1.real;
                if (!escribir(q.resultado, res, error)) return false;
                ip++;
                break;
            }

            // ── Asignación ──
            case asigna: {
                ValorVM v1;
                if (!leer(q.op1, v1, error)) return false;
                if (!escribir(q.resultado, v1, error)) return false;
                ip++;
                break;
            }

            // ── Relacionales ──
            case igual:
            case diferente:
            case menor:
            case menorigual:
            case mayor:
            case mayorigual: {
                ValorVM v1, v2, res;
                if (!leer(q.op1, v1, error) || !leer(q.op2, v2, error)) return false;
                res.tipo = TIPO_BOOL;

                if (esNumerico(v1.tipo) && esNumerico(v2.tipo)) {
                    double a = v1.comoNumero(), b = v2.comoNumero();
                    if      (q.oper == igual)      res.booleano = (a == b);
                    else if (q.oper == diferente)  res.booleano = (a != b);
                    else if (q.oper == menor)      res.booleano = (a <  b);
                    else if (q.oper == menorigual) res.booleano = (a <= b);
                    else if (q.oper == mayor)      res.booleano = (a >  b);
                    else                           res.booleano = (a >= b);
                } else if (v1.tipo == TIPO_BOOL && v2.tipo == TIPO_BOOL) {
                    bool a = v1.booleano, b = v2.booleano;
                    if      (q.oper == igual)      res.booleano = (a == b);
                    else if (q.oper == diferente)  res.booleano = (a != b);
                    else if (q.oper == menor)      res.booleano = (a <  b);
                    else if (q.oper == menorigual) res.booleano = (a <= b);
                    else if (q.oper == mayor)      res.booleano = (a >  b);
                    else                           res.booleano = (a >= b);
                } else {
                    std::string a = valorComoCadenaComparacion(v1);
                    std::string b = valorComoCadenaComparacion(v2);
                    if      (q.oper == igual)      res.booleano = (a == b);
                    else if (q.oper == diferente)  res.booleano = (a != b);
                    else if (q.oper == menor)      res.booleano = (a <  b);
                    else if (q.oper == menorigual) res.booleano = (a <= b);
                    else if (q.oper == mayor)      res.booleano = (a >  b);
                    else                           res.booleano = (a >= b);
                }
                if (!escribir(q.resultado, res, error)) return false;
                ip++;
                break;
            }

            // ── Lógicos ──
            case op_and:
            case op_or: {
                ValorVM v1, v2, res;
                if (!leer(q.op1, v1, error) || !leer(q.op2, v2, error)) return false;
                res.tipo = TIPO_BOOL;
                res.booleano = (q.oper == op_and) ? (v1.booleano && v2.booleano)
                                                  : (v1.booleano || v2.booleano);
                if (!escribir(q.resultado, res, error)) return false;
                ip++;
                break;
            }

            case op_not: {
                ValorVM v1, res;
                if (!leer(q.op1, v1, error)) return false;
                res.tipo = TIPO_BOOL;
                res.booleano = !v1.booleano;
                if (!escribir(q.resultado, res, error)) return false;
                ip++;
                break;
            }

            // ── Saltos ──
            case OP_GOTO:
                ip = q.resultado;
                break;

            case OP_GOTOF: {
                ValorVM cond;
                if (!leer(q.op1, cond, error)) return false;
                ip = (!cond.booleano) ? q.resultado : (ip + 1);
                break;
            }

            case OP_GOTOV: {
                ValorVM cond;
                if (!leer(q.op1, cond, error)) return false;
                ip = (cond.booleano) ? q.resultado : (ip + 1);
                break;
            }

            // ── Verificación de límites de arreglos ──
            case OP_VER: {
                ValorVM vIdx, vLi, vLs;
                if (!leer(q.op1, vIdx, error) || !leer(q.op2, vLi, error) || !leer(q.resultado, vLs, error))
                    return false;
                if (vIdx.entero < vLi.entero || vIdx.entero > vLs.entero) {
                    error = "Error en tiempo de ejecución: índice fuera de rango (" +
                            std::to_string(vIdx.entero) + " no está en [" +
                            std::to_string(vLi.entero) + ", " + std::to_string(vLs.entero) +
                            "], cuádruplo #" + std::to_string(ip) + ").";
                    return false;
                }
                ip++;
                break;
            }

            // ── Entrada / Salida ──
            case OP_OUT: {
                ValorVM val;
                if (!leer(q.resultado, val, error)) return false;
                if (onOutput) onOutput(val.comoTexto());
                ip++;
                break;
            }

            case OP_NL: {
                if (onOutput) onOutput("\n");
                ip++;
                break;
            }

            case OP_IN: {
                bool ok = true;
                int realDir = resolverDireccion(q.resultado, ok, error);
                if (!ok) return false;

                int tipoVar = tipoVariablePorDir(realDir);
                std::string nomVar = nombreVariablePorDir(realDir);
                std::string textoEntrada;

                if (!onInput || !onInput(nomVar, tipoVar, textoEntrada)) {
                    error = "Ejecución cancelada por el usuario durante input(" + nomVar + ").";
                    return false;
                }

                ValorVM val;
                if (!parsearConstante(tipoVar, textoEntrada, val)) {
                    error = "Entrada inválida '" + textoEntrada + "' para '" + nomVar +
                            "' (" + nombreTipoDato(tipoVar) + ").";
                    return false;
                }
                if (!escribir(realDir, val, error)) return false;
                ip++;
                break;
            }


            default:
                error = "Código de operación desconocido (" + std::to_string(q.oper) +
                        ") en cuádruplo #" + std::to_string(ip) + ".";
                return false;
        }
    }

    return true;
}