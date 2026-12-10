#ifndef LIA_VM_H
#define LIA_VM_H

#include <string>
#include <vector>
#include <functional>
#include "LIA.h"

struct ValorVM
{
    int tipo = TIPO_INT;
    long long entero = 0;
    double real = 0.0;
    char caracter = '\0';
    std::string cadena;
    bool booleano = false;

    double comoNumero() const;
    std::string comoTexto() const;
};

struct InfoVarVM
{
    int direccion;
    int tipo;
    int tamTotal;
    std::string nombre;
};

class MaquinaVirtualLIA
{
public:
    // Callbacks para conectar con la GUI (o consola)
    std::function<void(const std::string&)> onOutput;
    std::function<bool(const std::string& nombreVar, int tipo, std::string& entrada)> onInput;

    bool cargarLIAC(const std::string& rutaArchivo, std::string& error);
    bool ejecutar(std::string& error, int maxPasos = 1000000);

private:
    std::vector<ValorVM> memVars;
    std::vector<ValorVM> memCtes;
    std::vector<ValorVM> memTemps;
    std::vector<InfoVarVM> infoVars;
    std::vector<Cuadruplo> cuadruplos;

    int resolverDireccion(int dir, bool& ok, std::string& error) const;
    bool leer(int dir, ValorVM& destino, std::string& error) const;
    bool escribir(int dir, const ValorVM& valor, std::string& error);
    std::string nombreVariablePorDir(int dirReal) const;
    int tipoVariablePorDir(int dirReal) const;

    static bool parsearConstante(int tipo, const std::string& texto, ValorVM& destino);
};

#endif // LIA_VM_H