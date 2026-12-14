#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QFile>
#include <QFileInfo>
#include <QInputDialog>
#include "../LIA/LIA.h"
#include "../LIA/LIA_VM.h"
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QMessageBox>
#include <QTextCursor>
#include <QDir>


MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("-- LIA - Entorno de Compilación y Traducción --");
    setMinimumSize(1024, 700);

    // Widget central
    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    // Editor de código fuente
    editorCodigo = new CodeEditor();
    editorCodigo->setPlaceholderText("Escribe o abre un archivo de código LIA aquí...");
    editorCodigo->setFont(QFont("Courier New", 11));

    // -------------------------------------------------------------------------
    // CREACIÓN DEL PANEL DE PESTAÑAS (QTabWidget)
    // -------------------------------------------------------------------------
    tabPanel = new QTabWidget();

    // --- PESTAÑA 1: CONSOLAS DE ANÁLISIS ---
    QWidget *tabAnalisis = new QWidget();
    QVBoxLayout *layoutAnalisis = new QVBoxLayout(tabAnalisis);

    salidaTokens = new QTextEdit();
    salidaTokens->setReadOnly(true);
    salidaTokens->setPlaceholderText("Tokens identificados...");

    salidaSintaxis = new QTextEdit();
    salidaSintaxis->setReadOnly(true);
    salidaSintaxis->setPlaceholderText("Resultado del análisis sintáctico...");

    salidaErrores = new QTextEdit();
    salidaErrores->setReadOnly(true);
    salidaErrores->setPlaceholderText("Errores encontrados...");

    layoutAnalisis->addWidget(salidaTokens);
    layoutAnalisis->addWidget(salidaSintaxis);
    layoutAnalisis->addWidget(salidaErrores);

    // --- PESTAÑA 2: TABLA DE SÍMBOLOS Y CONSTANTES ---
    QWidget *tabSimbolosConstantes = new QWidget();
    QVBoxLayout *layoutSimbolos = new QVBoxLayout(tabSimbolosConstantes);

    tablaSimbolos = new QTableWidget();
    tablaSimbolos->setColumnCount(5);
    tablaSimbolos->setHorizontalHeaderLabels({"NID", "VARIABLE", "TIPO", "RAM", "AP"});
    tablaSimbolos->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    tablaConstantes = new QTableWidget();
    tablaConstantes->setColumnCount(3);
    tablaConstantes->setHorizontalHeaderLabels({"NCTE", "NOMBRE", "TIPO"});
    tablaConstantes->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    tablaDim = new QTableWidget();
    tablaDim->setColumnCount(4);
    tablaDim->setHorizontalHeaderLabels({"AP", "DIM", "m", "SIG"});
    tablaDim->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    layoutSimbolos->addWidget(tablaDim); 
    layoutSimbolos->addWidget(tablaSimbolos);
    layoutSimbolos->addWidget(tablaConstantes);

    // --- PESTAÑA 3: CUÁDRUPLOS ---
    QWidget *tabCuadruplos = new QWidget();
    QVBoxLayout *layoutCuadruplos = new QVBoxLayout(tabCuadruplos);

    chkModoNumerico = new QCheckBox("#");
    chkModoNumerico->setCursor(Qt::PointingHandCursor);

    tablaCuadruplos = new QTableWidget();
    tablaCuadruplos->setColumnCount(5);
    tablaCuadruplos->setHorizontalHeaderLabels({"Num", "COPER", "OP1", "OP2", "RES"});
    tablaCuadruplos->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    layoutCuadruplos->addWidget(chkModoNumerico);
    layoutCuadruplos->addWidget(tablaCuadruplos);

    // --- PESTAÑA 4: ESTADO DE PILAS ---
    QWidget *tabPilas = new QWidget();
    QVBoxLayout *layoutPilas = new QVBoxLayout(tabPilas);

    tablaPilas = new QTableWidget();
    tablaPilas->setColumnCount(6);
    tablaPilas->setHorizontalHeaderLabels({"OPERADORES", "OPERANDOS", "TIPOS", "SALTOS", "AVAILS", "DIMENSIONADAS"});
    tablaPilas->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    layoutPilas->addWidget(tablaPilas);

    // --- PESTAÑA 5: CONSOLA DE EJECUCIÓN (VM) ---
    QWidget *tabEjecucion = new QWidget();
    QVBoxLayout *layoutEjecucion = new QVBoxLayout(tabEjecucion);

    salidaEjecucion = new QTextEdit();
    salidaEjecucion->setReadOnly(true);
    salidaEjecucion->setFont(QFont("Courier New", 11));
    salidaEjecucion->setPlaceholderText("Salida del programa al ejecutar (.liac)...");
    layoutEjecucion->addWidget(salidaEjecucion);

    // AGREGAR TODAS LAS PESTAÑAS AL TAB PANEL
    tabPanel->addTab(tabAnalisis, "Análisis Léxico/Sintáctico");
    tabPanel->addTab(tabSimbolosConstantes, "Tabla Símbolos/Constantes");
    tabPanel->addTab(tabCuadruplos, "Cuádruplos");
    tabPanel->addTab(tabPilas, "Pilas Semánticas");
    tabPanel->addTab(tabEjecucion, "Consola");

    // -------------------------------------------------------------------------
    // SPLITTER Y LAYOUT GENERAL
    // -------------------------------------------------------------------------
    QSplitter *splitter = new QSplitter(Qt::Horizontal);
    splitter->addWidget(editorCodigo);
    splitter->addWidget(tabPanel);
    splitter->setStretchFactor(0, 1); // Distribución proporcional 50/50
    splitter->setStretchFactor(1, 1);

    // Botones de acción
    btnAbrir = new QPushButton("Abrir");
    btnGuardar = new QPushButton("Guardar");
    btnLimpiar = new QPushButton("Limpiar");
    btnAnalizar = new QPushButton("Analizar y Traducir");
    btnEjecutar = new QPushButton("Ejecutar");
    btnSalir = new QPushButton("Salir");

    // Identificadores para estilos especiales y cursor de mano
    btnAnalizar->setObjectName("btnAnalizar");
    btnEjecutar->setObjectName("btnEjecutar");
    btnSalir->setObjectName("btnSalir");
    for (QPushButton *btn : {btnAbrir, btnGuardar, btnLimpiar, btnAnalizar, btnEjecutar, btnSalir}) {
        btn->setCursor(Qt::PointingHandCursor);
    }

    QHBoxLayout *layoutBotones = new QHBoxLayout();
    layoutBotones->addWidget(btnAbrir);
    layoutBotones->addWidget(btnGuardar);
    layoutBotones->addWidget(btnLimpiar);
    layoutBotones->addWidget(btnAnalizar);
    layoutBotones->addWidget(btnEjecutar);
    layoutBotones->addStretch();
    layoutBotones->addWidget(btnSalir);

    QVBoxLayout *layoutPrincipal = new QVBoxLayout(central);
    layoutPrincipal->addWidget(splitter);
    layoutPrincipal->addLayout(layoutBotones);

    // Conexión de eventos
    connect(btnAbrir, &QPushButton::clicked, this, &MainWindow::onAbrir);
    connect(btnGuardar, &QPushButton::clicked, this, &MainWindow::onGuardar);
    connect(btnLimpiar, &QPushButton::clicked, this, &MainWindow::onLimpiar);
    connect(btnAnalizar, &QPushButton::clicked, this, &MainWindow::onAnalizar);
    connect(btnEjecutar, &QPushButton::clicked, this, &MainWindow::onEjecutar);
    connect(btnSalir, &QPushButton::clicked, this, &QWidget::close);
    
    configurarMenusYBarra();
    configurarBarraEstado();
    aplicarTema(temaOscuro);
    connect(editorCodigo, &QPlainTextEdit::cursorPositionChanged,
            this, &MainWindow::actualizarPosicionCursor);

    reiniciarEstadoSemantico(ultimoEstado);
    connect(chkModoNumerico, &QCheckBox::toggled, this, &MainWindow::actualizarTablaCuadruplos);
    connect(editorCodigo, &QPlainTextEdit::textChanged, this, [this]() { rutaUltimoLIAC.clear(); }); // AGREGAR
    showMaximized();                                                                                 // MOVER AQUÍ
}

void MainWindow::configurarMenusYBarra() {
    // --- Acciones con atajos de teclado ---
    QAction *actNuevo = new QAction("Nuevo", this);
    actNuevo->setShortcut(QKeySequence::New); // Ctrl+N
    connect(actNuevo, &QAction::triggered, this, &MainWindow::onNuevo);

    QAction *actAbrir = new QAction("Abrir...", this);
    actAbrir->setShortcut(QKeySequence::Open); // Ctrl+O
    connect(actAbrir, &QAction::triggered, this, &MainWindow::onAbrir);

    QAction *actGuardar = new QAction("Guardar", this);
    actGuardar->setShortcut(QKeySequence::Save); // Ctrl+S
    connect(actGuardar, &QAction::triggered, this, &MainWindow::onGuardar);

    QAction *actSalir = new QAction("Salir", this);
    actSalir->setShortcut(QKeySequence::Quit);
    connect(actSalir, &QAction::triggered, this, &QWidget::close);

    QAction *actAnalizar = new QAction("Analizar", this);
    actAnalizar->setShortcut(QKeySequence(Qt::Key_F5)); // F5
    connect(actAnalizar, &QAction::triggered, this, &MainWindow::onAnalizar);

    QAction *actEjecutar = new QAction("Ejecutar", this);
    actEjecutar->setShortcut(QKeySequence(Qt::Key_F6));
    connect(actEjecutar, &QAction::triggered, this, &MainWindow::onEjecutar);

    // --- Barra de Menús ---
    QMenu *menuArchivo = menuBar()->addMenu("&Archivo");
    menuArchivo->addAction(actNuevo);
    menuArchivo->addAction(actAbrir);
    menuArchivo->addAction(actGuardar);
    menuArchivo->addSeparator();
    menuArchivo->addAction(actSalir);

    QMenu *menuCompilar = menuBar()->addMenu("&Compilar");
    menuCompilar->addAction(actAnalizar);
    menuCompilar->addAction(actEjecutar);

    QMenu *menuVer = menuBar()->addMenu("&Ver");
    actTema = new QAction("Tema Claro", this);                               
    connect(actTema, &QAction::triggered, this, &MainWindow::onCambiarTema); 
    menuVer->addAction(actTema);
}

void MainWindow::configurarBarraEstado() {
    lblEstado  = new QLabel("  Listo  ");
    lblArchivo = new QLabel("Sin título.lia");
    lblCursor  = new QLabel("Ln 1, Col 1");

    statusBar()->addWidget(lblEstado);
    statusBar()->addPermanentWidget(lblArchivo);
    statusBar()->addPermanentWidget(lblCursor);
}

void MainWindow::actualizarPosicionCursor() {
    QTextCursor c = editorCodigo->textCursor();
    lblCursor->setText(QString("Ln %1, Col %2")
                           .arg(c.blockNumber() + 1)
                           .arg(c.positionInBlock() + 1));
}

void MainWindow::onNuevo() {
    editorCodigo->clear();
    rutaArchivoActual.clear();
    rutaUltimoLIAC.clear();
    lblArchivo->setText("Sin título.lia");
    lblEstado->setText("  Listo  ");
    lblEstado->setStyleSheet("");
}

void MainWindow::onCambiarTema() {
    temaOscuro = !temaOscuro;
    aplicarTema(temaOscuro);
    actTema->setText(temaOscuro ? "Tema Claro" : "Tema Oscuro");
}

void MainWindow::aplicarTema(bool oscuro) {
    if (oscuro) {
        setStyleSheet(R"(
            QMainWindow, QWidget { background-color: #1E1E1E; color: #D4D4D4; font-family: 'Segoe UI'; font-size: 10pt; }
            QMenuBar { background-color: #2D2D30; color: #CCCCCC; border-bottom: 1px solid #3E3E42; }
            QMenuBar::item:selected { background-color: #3E3E42; }
            QMenu { background-color: #252526; color: #CCCCCC; border: 1px solid #454545; }
            QMenu::item:selected { background-color: #094771; }
            QToolBar { background-color: #252526; border-bottom: 1px solid #3E3E42; spacing: 6px; padding: 4px; }
            QToolButton { background-color: transparent; color: #D4D4D4; padding: 5px 10px; border-radius: 4px; }
            QToolButton:hover { background-color: #3E3E42; }
            QPlainTextEdit, QTextEdit { background-color: #1E1E1E; color: #D4D4D4; border: 1px solid #3E3E42; selection-background-color: #264F78; }
            QTabWidget::pane { border: 1px solid #3E3E42; background-color: #1E1E1E; }
            QTabBar::tab { background-color: #2D2D30; color: #969696; padding: 6px 14px; border: 1px solid #3E3E42; border-bottom: none; }
            QTabBar::tab:selected { background-color: #1E1E1E; color: #FFFFFF; border-top: 2px solid #007ACC; }
            QTableWidget { background-color: #1E1E1E; alternate-background-color: #252526; color: #D4D4D4; gridline-color: #333337; border: 1px solid #3E3E42; }
            QHeaderView::section { background-color: #2D2D30; color: #CCCCCC; padding: 5px; border: 1px solid #3E3E42; font-weight: bold; }
            QStatusBar { background-color: #007ACC; color: #FFFFFF; }
            QStatusBar QLabel { background-color: transparent; color: #FFFFFF; padding: 0 8px; }
            QSplitter::handle { background-color: #3E3E42; }
            QPushButton {
                background-color: #2D2D30;
                color: #D4D4D4;
                border: 1px solid #3E3E42;
                border-radius: 5px;
                padding: 7px 16px;
                font-weight: 500;
            }
            QPushButton:hover {
                background-color: #3E3E42;
                border: 1px solid #007ACC;
                color: #FFFFFF;
            }
            QPushButton:pressed {
                background-color: #094771;
                padding-top: 8px;
                padding-bottom: 6px;
            }
            QPushButton#btnAnalizar {
                background-color: #007ACC;
                color: #FFFFFF;
                border: 1px solid #007ACC;
                font-weight: bold;
            }
            QPushButton#btnAnalizar:hover {
                background-color: #1C97EA;
                border: 1px solid #4FC3F7;
            }
            QPushButton#btnAnalizar:pressed {
                background-color: #005A9E;
            }
            QPushButton#btnSalir:hover {
                background-color: #B71C1C;
                border: 1px solid #E53935;
                color: #FFFFFF;
            }
        )");
    } else {
        setStyleSheet(R"(
            QMainWindow, QWidget { background-color: #F3F3F3; color: #1E1E1E; font-family: 'Segoe UI'; font-size: 10pt; }
            QToolBar { background-color: #EAEAEA; border-bottom: 1px solid #CCCCCC; spacing: 6px; padding: 4px; }
            QToolButton { padding: 5px 10px; border-radius: 4px; }
            QToolButton:hover { background-color: #DCDCDC; }
            QPlainTextEdit, QTextEdit { background-color: #FFFFFF; color: #1E1E1E; border: 1px solid #CCCCCC; }
            QTableWidget { background-color: #FFFFFF; alternate-background-color: #F7F7F7; gridline-color: #E0E0E0; }
            QHeaderView::section { background-color: #E5E5E5; color: #1E1E1E; padding: 5px; border: 1px solid #CCCCCC; font-weight: bold; }
            QStatusBar { background-color: #007ACC; color: #FFFFFF; }
            QStatusBar QLabel { background-color: transparent; color: #FFFFFF; padding: 0 8px; }
            QPushButton {
                background-color: #E5E5E5;
                color: #1E1E1E;
                border: 1px solid #CCCCCC;
                border-radius: 5px;
                padding: 7px 16px;
                font-weight: 500;
            }
            QPushButton:hover {
                background-color: #D6E9F8;
                border: 1px solid #007ACC;
            }
            QPushButton:pressed {
                background-color: #B8D9F3;
                padding-top: 8px;
                padding-bottom: 6px;
            }
            QPushButton#btnAnalizar {
                background-color: #007ACC;
                color: #FFFFFF;
                border: 1px solid #007ACC;
                font-weight: bold;
            }
            QPushButton#btnAnalizar:hover {
                background-color: #1C97EA;
            }
            QPushButton#btnSalir:hover {
                background-color: #D32F2F;
                border: 1px solid #B71C1C;
                color: #FFFFFF;
            }
        )");
    }
}

QString MainWindow::obtenerCarpetaProyectos()
{
    QString ruta = "C:/dev/LIA/LIA_Proyects";
    QDir dir(ruta);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    return ruta;
}

void MainWindow::onAbrir() {
    QString archivo = QFileDialog::getOpenFileName(
        this,
        "Abrir archivo LIA",
        obtenerCarpetaProyectos(),
        "Archivos LIA (*.lia);;Archivos de texto (*.txt);;Todos (*)"
    );
    if (!archivo.isEmpty()) {
        QFile file(archivo);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            editorCodigo->setPlainText(in.readAll());
            file.close();
            rutaArchivoActual = archivo;
            lblArchivo->setText(QFileInfo(archivo).fileName());
        }
    }
}

void MainWindow::onGuardar() {
    QString rutaSugerida = rutaArchivoActual.isEmpty()
                               ? obtenerCarpetaProyectos() + "/programa.lia"
                               : rutaArchivoActual;

    QString archivo = QFileDialog::getSaveFileName(
        this,
        "Guardar archivo LIA",
        rutaSugerida,
        "Archivos LIA (*.lia);;Archivos de texto (*.txt);;Todos (*)"
    );
    if (!archivo.isEmpty()) {
        if (!archivo.endsWith(".lia", Qt::CaseInsensitive) &&
            !archivo.endsWith(".txt", Qt::CaseInsensitive)) {
            archivo += ".lia";
        }

        QFile file(archivo);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out << editorCodigo->toPlainText();
            file.close();
            rutaArchivoActual = archivo;
            lblArchivo->setText(QFileInfo(archivo).fileName());
        }
    }
}

// Limpiar todas las vistas y tablas
void MainWindow::onLimpiar() {
    editorCodigo->clear();
    salidaTokens->clear();
    salidaSintaxis->clear();
    salidaErrores->clear();
    salidaEjecucion->clear();
    rutaUltimoLIAC.clear();

    tablaSimbolos->setRowCount(0);
    tablaConstantes->setRowCount(0);
    tablaCuadruplos->setRowCount(0);
    tablaPilas->setRowCount(0);
    tablaDim->setRowCount(0);
    
    reiniciarEstadoSemantico(ultimoEstado);
}

// funcion que convierte el numero del tipo a su nombre real
QString nombreTipo(TokenType tipo)
{
    switch (tipo)
    {
    case reservada:
        return "reservada";
    case identificador:
        return "identificador";
    case enteros:
        return "entero";
    case reales:
        return "real";
    case notacion_cientifica:
        return "notacion_cientifica";
    case suma:
        return "suma";
    case resta:
        return "resta";
    case multiplicacion:
        return "multiplicacion";
    case division:
        return "division";
    case asigna:
        return "asignacion";
    case igual:
        return "igual";
    case menor:
        return "menor";
    case menorigual:
        return "menor_igual";
    case mayor:
        return "mayor";
    case mayorigual:
        return "mayor_igual";
    case diferente:
        return "diferente";
    case op_not:
        return "op_not";
    case op_and:
        return "op_and";
    case op_or:
        return "op_or";
    case parentesis_abre:
        return "parentesis_abre";
    case parentesis_cierra:
        return "parentesis_cierra";
    case corchete_abre:
        return "corchete_abre";
    case corchete_cierra:
        return "corchete_cierra";
    case punto_coma:
        return "punto_coma";
    case coma:
        return "coma";
    case cte_caracter:
        return "cte_caracter";
    case cte_string:
        return "cte_string";
    case comentario_linea:
        return "comentario";
    case modulus:
        return "modulo";
    case llave_abre:
        return "llave_abre";
    case llave_cierra:
        return "llave_cierra";
    case dos_puntos:
        return "dos_puntos";
    case res_class:
        return "reservada: class";
    case res_endclass:
        return "reservada: endclass";
    case res_int:
        return "reservada: int";
    case res_float:
        return "reservada: float";
    case res_char:
        return "reservada: char";
    case res_string:
        return "reservada: string";
    case res_bool:
        return "reservada: bool";
    case res_if:
        return "reservada: if";
    case res_else:
        return "reservada: else";
    case res_do:
        return "reservada: do";
    case res_while:
        return "reservada: while";
    case res_input:
        return "reservada: input";
    case res_output:
        return "reservada: output";
    case res_def:
        return "reservada: def";
    case res_dowhile:
        return "reservada: dowhile";
    case res_break:
        return "reservada: break";
    case res_loop:
        return "reservada: loop";
    case err_numreal_incompleto:
        return "ERROR: numero real incompleto";
    case err_numreal_exponencial_incompleto:
        return "ERROR: exponencial incompleto";
    case err_numreal_exponencial_invalido:
        return "ERROR: exponencial invalido";
    case err_and_incompleto:
        return "ERROR: && incompleto";
    case err_or_incompleto:
        return "ERROR: || incompleto";
    case err_cte_caracter_vacio:
        return "ERROR: caracter vacio";
    case err_caracter_no_reconocido:
        return "ERROR: caracter no reconocido";
    case err_cte_caracter_incompleto:
        return "ERROR: caracter incompleto";
    default:
        return "desconocido";
    }
}

void MainWindow::onAnalizar()
{
    qDebug() << "Entre a onAnalizar()";
    std::string codigo = editorCodigo->toPlainText().toStdString();

    if (codigo.empty())
    {
        salidaErrores->setText("No hay código para analizar.");
        return;
    }

    // Limpiar paneles de salida
    salidaTokens->clear();
    salidaSintaxis->clear();
    salidaErrores->clear();

    // 1. Análisis Léxico
    std::vector<token> tokens = AnalizarLexico(codigo);
    QString textoTokens = "";
    QString textoErrores = "";

    for (const auto &t : tokens)
    {
        QString linea = QString("TIPO: [%1] |LEXEMA: '%2' | Fila %3, Col %4\n")
                            .arg(nombreTipo(t.tipo))
                            .arg(QString::fromStdString(t.lexema))
                            .arg(t.fila)
                            .arg(t.columna);

        if (t.tipo >= 500)
            textoErrores += linea; // Error léxico 
        else
            textoTokens += linea;
    }

    // 2. Análisis Sintáctico y Semántico
    AnalizadorSintactico sintactico;
    sintactico.analizar(codigo);

    // Panel de Sintaxis 
    QString textoSintaxis = "";
    if (sintactico.exitoso)
    {
        textoSintaxis = "Análisis sintáctico correcto.";
    }
    else
    {
        textoSintaxis = "Errores sintácticos:\n\n";
        for (const auto &err : sintactico.errores)
        {
            textoSintaxis += QString("Fila %1, Col %2: %3\n")
                                 .arg(err.fila)
                                 .arg(err.columna)
                                 .arg(QString::fromStdString(err.mensaje));
        }
    }

    // 3. Errores Semánticos 
    for (const auto &err : sintactico.semantica.errores)
    {
        textoErrores += QString("Fila %1, Col %2: %3\n")
                            .arg(err.fila)
                            .arg(err.columna)
                            .arg(QString::fromStdString(err.mensaje));
    }

    // Mostrar los resultados finales en las 3 ventanas
    salidaTokens->setText(textoTokens.isEmpty() ? "Sin tokens." : textoTokens);
    salidaSintaxis->setText(textoSintaxis);
    salidaErrores->setText(textoErrores.isEmpty() ? "Sin errores." : textoErrores);

    // --- A) TABLA DE SÍMBOLOS ---
    tablaSimbolos->setRowCount(0);
    for (size_t i = 0; i < sintactico.semantica.tabla_simbolos.size(); ++i)
    {
        const auto &s = sintactico.semantica.tabla_simbolos[i];
        int row = tablaSimbolos->rowCount();
        tablaSimbolos->insertRow(row);
        tablaSimbolos->setItem(row, 0, new QTableWidgetItem(QString::number(i + 1)));       // NID desde 1
        tablaSimbolos->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(s.nombre)));
        tablaSimbolos->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(nombreTipoDato(s.tipo))));
        tablaSimbolos->setItem(row, 3, new QTableWidgetItem(QString::number(s.direccion))); // Dirección RAM (1000, 1001...)
        tablaSimbolos->setItem(row, 4, new QTableWidgetItem(
            s.apuntadorDim == -1 ? QString("--") : QString::number(s.apuntadorDim + 1)));  // AP: nodo en tabla_dim (base 1)
    }

    // --- B) TABLA DE CONSTANTES ---
    tablaConstantes->setRowCount(0);
    for (size_t i = 0; i < sintactico.semantica.tabla_constantes.size(); ++i)
    {
        const auto &c = sintactico.semantica.tabla_constantes[i];
        int row = tablaConstantes->rowCount();
        tablaConstantes->insertRow(row);
        tablaConstantes->setItem(row, 0, new QTableWidgetItem(QString::number(c.direccion))); // Dir CTE (10000, 10001...)
        tablaConstantes->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(c.valor)));
        tablaConstantes->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(nombreTipoDato(c.tipo))));
    }

    // --- B2) TABLA DE DIMENSIONES ---
    tablaDim->setRowCount(0);
    for (size_t i = 0; i < sintactico.semantica.tabla_dim.size(); ++i)
    {
        const auto &n = sintactico.semantica.tabla_dim[i];
        int row = tablaDim->rowCount();
        tablaDim->insertRow(row);
        tablaDim->setItem(row, 0, new QTableWidgetItem(QString::number(i + 1)));
        tablaDim->setItem(row, 1, new QTableWidgetItem(QString::number(n.dim)));
        tablaDim->setItem(row, 2, new QTableWidgetItem(QString::number(n.m)));
        tablaDim->setItem(row, 3, new QTableWidgetItem(n.sig == -1 ? QString("--") : QString::number(n.sig + 1)));
    }

    // --- C) TABLA DE CUÁDRUPLOS ---
    ultimoEstado = sintactico.semantica;
    actualizarTablaCuadruplos();

    // --- D) ESTADO DE LAS PILAS SEMÁNTICAS ---
    tablaPilas->setRowCount(0);
    size_t maxFilas = std::max({
        sintactico.semantica.pila_operadores.size(),
        sintactico.semantica.pila_operandos.size(),
        sintactico.semantica.pila_tipos.size(),
        sintactico.semantica.pila_saltos.size(),
        sintactico.semantica.pila_avails.size(),
        sintactico.semantica.pila_dimensionadas.size()
    });

    for (size_t i = 0; i < maxFilas; ++i)
    {
        int row = tablaPilas->rowCount();
        tablaPilas->insertRow(row);

        // Se usa nombreOperador() para convertir el código numérico a símbolo (+)
        QString oper  = (i < sintactico.semantica.pila_operadores.size()) 
                          ? QString::fromStdString(nombreOperador(sintactico.semantica.pila_operadores[i])) 
                          : "";
        QString opnd  = (i < sintactico.semantica.pila_operandos.size())  
                          ? QString::fromStdString(sintactico.semantica.pila_operandos[i].nombre) 
                          : "";
        QString tipo  = (i < sintactico.semantica.pila_tipos.size())      
                          ? QString::fromStdString(nombreTipoDato(sintactico.semantica.pila_tipos[i])) 
                          : "";
        QString salto = (i < sintactico.semantica.pila_saltos.size())     
                          ? QString::number(sintactico.semantica.pila_saltos[i]) 
                          : "";
        QString avail = (i < sintactico.semantica.pila_avails.size())     
                          ? QString::fromStdString(nombreTemporal(sintactico.semantica.pila_avails[i])) 
                          : "";

        QString dimInfo = "";
        if (i < sintactico.semantica.pila_dimensionadas.size()) {
            const auto &info = sintactico.semantica.pila_dimensionadas[i];
            QString nomVar = (info.idxSimbolo >= 0 && info.idxSimbolo < static_cast<int>(sintactico.semantica.tabla_simbolos.size()))
                               ? QString::fromStdString(sintactico.semantica.tabla_simbolos[info.idxSimbolo].nombre)
                               : "error";
            dimInfo = QString("%1 (dim %2, %3)")
                          .arg(nomVar)
                          .arg(info.dimActual)
                          .arg(QString::fromStdString(nombreTipoDato(info.tipoElemento)));
        }

        tablaPilas->setItem(row, 0, new QTableWidgetItem(oper));
        tablaPilas->setItem(row, 1, new QTableWidgetItem(opnd));
        tablaPilas->setItem(row, 2, new QTableWidgetItem(tipo));
        tablaPilas->setItem(row, 3, new QTableWidgetItem(salto));
        tablaPilas->setItem(row, 4, new QTableWidgetItem(avail));
        tablaPilas->setItem(row, 5, new QTableWidgetItem(dimInfo));
    }

    bool sinErroresTexto = textoErrores.isEmpty();
    bool sinErroresSemanticos = sintactico.exitosoSemantico;

    if (sinErroresTexto && sintactico.exitoso && sinErroresSemanticos) {
        QString carpetaProyectos = obtenerCarpetaProyectos();
        QString nombreBase = rutaArchivoActual.isEmpty()
                                 ? "salida"
                                 : QFileInfo(rutaArchivoActual).completeBaseName();
        QString rutaLIAC = carpetaProyectos + "/" + nombreBase + ".liac";

        if (generarArchivoLIAC(sintactico.semantica, rutaLIAC.toLocal8Bit().toStdString())) {
            rutaUltimoLIAC = rutaLIAC;
            salidaSintaxis->append("\nArchivo objeto generado: " + rutaLIAC);
            lblEstado->setText("   Compilación exitosa (.liac generado)  ");
            lblEstado->setStyleSheet("background-color: #2E7D32; color: white; font-weight: bold; border-radius: 3px;");
        } else {
            rutaUltimoLIAC.clear();
            salidaErrores->append("Error al escribir el archivo objeto: " + rutaLIAC);
            lblEstado->setText("   Error al generar .liac  ");
            lblEstado->setStyleSheet("background-color: #C62828; color: white; font-weight: bold; border-radius: 3px;");
        }
    } else if (!sintactico.exitoso) {
        rutaUltimoLIAC.clear();
        lblEstado->setText("   Error sintáctico  ");
        lblEstado->setStyleSheet("background-color: #C62828; color: white; font-weight: bold; border-radius: 3px;");
    } else if (!sinErroresSemanticos) {
        rutaUltimoLIAC.clear();
        lblEstado->setText("   Errores semánticos  ");
        lblEstado->setStyleSheet("background-color: #EF6C00; color: white; font-weight: bold; border-radius: 3px;");
    } else {
        rutaUltimoLIAC.clear();
        lblEstado->setText("   Errores léxicos  ");
        lblEstado->setStyleSheet("background-color: #C62828; color: white; font-weight: bold; border-radius: 3px;");
    }
}

void MainWindow::actualizarTablaCuadruplos()
{
    bool modoNumerico = chkModoNumerico->isChecked();
    tablaCuadruplos->setRowCount(0);

    for (size_t i = 0; i < ultimoEstado.tabla_cuadruplos.size(); ++i)
    {
        const auto &q = ultimoEstado.tabla_cuadruplos[i];
        int row = tablaCuadruplos->rowCount();
        tablaCuadruplos->insertRow(row);

        QString txtOper = modoNumerico
                            ? QString::number(q.oper)
                            : QString::fromStdString(nombreOperador(q.oper));
        QString txtOp1  = modoNumerico
                            ? QString::number(q.op1)
                            : QString::fromStdString(traducirOperando(ultimoEstado, q.op1));
        QString txtOp2  = modoNumerico
                            ? QString::number(q.op2)
                            : QString::fromStdString(traducirOperando(ultimoEstado, q.op2));
        QString txtRes  = modoNumerico
                            ? QString::number(q.resultado)
                            : QString::fromStdString(esOperadorSalto(q.oper)
                                                        ? traducirDestinoSalto(q.resultado)
                                                        : traducirOperando(ultimoEstado, q.resultado));

        tablaCuadruplos->setItem(row, 0, new QTableWidgetItem(QString::number(i + 1)));
        tablaCuadruplos->setItem(row, 1, new QTableWidgetItem(txtOper));
        tablaCuadruplos->setItem(row, 2, new QTableWidgetItem(txtOp1));
        tablaCuadruplos->setItem(row, 3, new QTableWidgetItem(txtOp2));
        tablaCuadruplos->setItem(row, 4, new QTableWidgetItem(txtRes));
    }
}

void MainWindow::onEjecutar()
{
    // Compilar primero si aún no hay .liac generado
    if (rutaUltimoLIAC.isEmpty()) {
        onAnalizar();
        if (rutaUltimoLIAC.isEmpty()) {
            QMessageBox::warning(this, "Ejecución LIA",
                                 "Corrige los errores de compilación antes de ejecutar.");
            return;
        }
    }

    salidaEjecucion->clear();
    tabPanel->setCurrentIndex(4);

    MaquinaVirtualLIA vm;
    std::string error;

    if (!vm.cargarLIAC(rutaUltimoLIAC.toLocal8Bit().toStdString(), error)) {
        salidaEjecucion->setText("Error al cargar .liac:\n" + QString::fromStdString(error));
        lblEstado->setText("   Error al cargar .liac  ");
        lblEstado->setStyleSheet("background-color: #C62828; color: white; font-weight: bold; border-radius: 3px;");
        return;
    }

    vm.onOutput = [this](const std::string& texto) {
        salidaEjecucion->moveCursor(QTextCursor::End);
        salidaEjecucion->insertPlainText(QString::fromStdString(texto));
    };

    vm.onInput = [this](const std::string& nombreVar, int tipo, std::string& entrada) -> bool {
        bool ok = false;
        QString prompt = QString("Ingresa valor para '%1' (%2):")
                             .arg(QString::fromStdString(nombreVar))
                             .arg(QString::fromStdString(nombreTipoDato(tipo)));
        QString valor = QInputDialog::getText(this, "Input LIA", prompt, QLineEdit::Normal, "", &ok);
        if (!ok) return false;
        entrada = valor.toStdString();
        salidaEjecucion->moveCursor(QTextCursor::End);
        salidaEjecucion->insertPlainText("> " + QString::fromStdString(nombreVar) + " = " + valor + "\n");
        return true;
    };

    if (vm.ejecutar(error)) {
        salidaEjecucion->append("\n--- Programa finalizado correctamente ---");
        lblEstado->setText("   Ejecución exitosa  ");
        lblEstado->setStyleSheet("background-color: #2E7D32; color: white; font-weight: bold; border-radius: 3px;");
    } else {
        salidaEjecucion->append("\n--- ERROR DE EJECUCIÓN ---\n" + QString::fromStdString(error));
        lblEstado->setText("   Error en ejecución  ");
        lblEstado->setStyleSheet("background-color: #C62828; color: white; font-weight: bold; border-radius: 3px;");
    }
}