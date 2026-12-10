#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include "codeeditor.h"
#include <QLabel>
#include <QAction>
#include <QCheckBox>
#include "../LIA/LIA.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);

private slots:
    void onAbrir();
    void onGuardar();
    void onLimpiar();
    void onAnalizar();
    void onEjecutar();
    void onNuevo();
    void onCambiarTema();
    void actualizarPosicionCursor();

private:
    // Editor principal de código
    CodeEditor *editorCodigo;

    // Componente de Pestañas (Tabbed Pane)
    QTabWidget *tabPanel;

    // Pestaña 1: Consolas de Análisis
    QTextEdit *salidaTokens;
    QTextEdit *salidaSintaxis;
    QTextEdit *salidaErrores;

    // Pestaña 2: Tablas de Símbolos y Constantes
    QTableWidget *tablaSimbolos;
    QTableWidget *tablaConstantes;

    // Pestaña 3: Cuádruplos
    QTableWidget *tablaCuadruplos;

    // Pestaña 4: Pilas del Analizador Semántico
    QTableWidget *tablaPilas;

    //Pestaña 5: tabla de dimensiones
    QTableWidget *tablaDim;

    // Pestaña 5: Consola de Ejecución (VM)
    QTextEdit *salidaEjecucion;

    QString obtenerCarpetaProyectos();

    // Botones de la interfaz
    QPushButton *btnAbrir;
    QPushButton *btnGuardar;
    QPushButton *btnLimpiar;
    QPushButton *btnAnalizar;
    QPushButton *btnEjecutar;
    QPushButton *btnSalir;

    QLabel *lblArchivo;
    QLabel *lblCursor;
    QLabel *lblEstado;
    QAction *actTema;
    QCheckBox *chkModoNumerico;
    EstadoSemantico ultimoEstado;
    bool temaOscuro = true;
    QString rutaArchivoActual;
    QString rutaUltimoLIAC;

    void actualizarTablaCuadruplos();
    void configurarMenusYBarra();
    void configurarBarraEstado();
    void aplicarTema(bool oscuro);
};

#endif // MAINWINDOW_H