/*
 * Sistema de Gestion y Control de Calidad - S.A. Veracruz
 * Control de calidad de citricos, gestion de lotes y lista de riesgos en RAM.
 */

#include <conio.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

/* --- Constantes --- */

#define FILE_USUARIOS "Usuarios.dat"
#define FILE_ANALISIS "Analisis.dat"
#define TEMP_ANALISIS "TempAnalisis.dat"

#define TECLA_ARRIBA 72
#define TECLA_ABAJO 80
#define TECLA_ENTER 13
#define TECLA_ESC 27
#define TECLA_BACKSPACE 8

#define COLOR_FONDO 0
#define COLOR_TEXTO_GRIS 8
#define COLOR_TEXTO_PRINCIPAL 10
#define COLOR_TEXTO_CYAN 11
#define COLOR_TEXTO_ROJO 12
#define COLOR_TEXTO_SECUNDARIO 14
#define COLOR_TEXTO_BLANCO 15

#define ESTADO_APROBADO 1
#define ESTADO_REPROCESAR 2
#define ESTADO_BLOQUEADO 3

/* --- Estructuras --- */

typedef struct {
  int id;
  char nombreUsuario[33];
  char contrasena[33];
  char nombreCompleto[100];
} Usuario;

typedef struct {
  int idLote;
  int tipoProducto; // 1: Jugo Concentrado, 2: Aceite Esencial
  float ph;
  float acidez;
  bool inocuidad;
  int estado;       // 1: Aprobado, 2: Reprocesar, 3: Bloqueado
  bool activo;      // Baja logica
} RegistroCalidad;

typedef struct NodoCalidad {
  RegistroCalidad datos;
  struct NodoCalidad *siguiente;
} NodoCalidad;

Usuario usuarioActual;

/* --- Prototipos --- */

// Utilidades de consola
void gotoxy(int x, int y);
void color(int texto, int fondo);
void ocultarCursor(void);
void mostrarCursor(void);
void limpiarPantalla(void);
int obtenerAnchoConsola(void);
int obtenerAltoConsola(void);
void centrarTexto(const char *texto, int y, int colorTexto);
void dibujarRecuadro(int x1, int y1, int x2, int y2, int colorLinea);
void mostrarMensaje(const char *mensaje, int colorTexto);
void pausar(void);
bool leerInput(char *buffer, int longitudMax, bool esPassword);
bool parsearEntero(const char *texto, int *salida);
bool parsearFloat(const char *texto, float *salida);

// Pantallas y menus
void mostrarSplashScreen(void);
void mostrarEncabezado(void);
void mostrarDespedida(void);
int menuNavegable(const char *titulo, const char *opciones[], int numOpciones);

// Usuarios y autenticacion
bool validarNombreUsuario(const char *usuario);
bool validarContrasena(const char *pass);
bool existeUsuario(const char *usuario);
int obtenerSiguienteIdUsuario(void);
void menuAcceso(void);
void registrarUsuario(void);
bool iniciarSesion(void);

// CRUD de analisis (archivos binarios)
int calcularEstado(float ph, float acidez, bool inocuidad);
bool existeLoteActivo(int idLote);
void ayudaContextual(const char *texto, int colorTexto);
void menuPrincipal(void);
void crearArchivoAnalisis(void);
void grabarAnalisis(void);
void bajaLogicaAnalisis(void);
void bajaFisicaAnalisis(void);
void modificarAnalisis(void);
void listarAnalisisArchivo(void);
void consultarAnalisis(void);

// Lista enlazada (gestion de riesgos en RAM)
void crearYMostrarEstructuraDinamica(NodoCalidad **listaGlobal);
void insertarOrdenado(NodoCalidad **cabeza, NodoCalidad *nuevo);
NodoCalidad *crearNodo(RegistroCalidad reg);
void mostrarLista(NodoCalidad *cabeza);
void liberarLista(NodoCalidad **cabeza);

/* --- main --- */

int main(void) {
  SetConsoleOutputCP(65001);
  ocultarCursor();
  system("title S.A. VERACRUZ - Calidad y Despacho");

  mostrarSplashScreen();
  menuAcceso();

  return 0;
}

/* --- Utilidades de consola --- */

int obtenerAnchoConsola(void) {
  CONSOLE_SCREEN_BUFFER_INFO csbi;
  if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
    return csbi.srWindow.Right - csbi.srWindow.Left + 1;
  }
  return 120;
}

int obtenerAltoConsola(void) {
  CONSOLE_SCREEN_BUFFER_INFO csbi;
  if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
    return csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
  }
  return 30;
}

void gotoxy(int x, int y) {
  HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
  COORD pos = {(SHORT)x, (SHORT)y};
  SetConsoleCursorPosition(hConsole, pos);
}

void color(int texto, int fondo) {
  HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
  SetConsoleTextAttribute(hConsole, (WORD)((fondo << 4) | texto));
}

void ocultarCursor(void) {
  HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
  CONSOLE_CURSOR_INFO cursorInfo;
  GetConsoleCursorInfo(hConsole, &cursorInfo);
  cursorInfo.bVisible = FALSE;
  SetConsoleCursorInfo(hConsole, &cursorInfo);
}

void mostrarCursor(void) {
  HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
  CONSOLE_CURSOR_INFO cursorInfo;
  GetConsoleCursorInfo(hConsole, &cursorInfo);
  cursorInfo.bVisible = TRUE;
  SetConsoleCursorInfo(hConsole, &cursorInfo);
}

void limpiarPantalla(void) { system("cls"); }

void dibujarRecuadro(int x1, int y1, int x2, int y2, int colorLinea) {
  color(colorLinea, COLOR_FONDO);
  for (int i = x1 + 1; i < x2; i++) {
    gotoxy(i, y1);
    printf("═");
    gotoxy(i, y2);
    printf("═");
  }
  for (int i = y1 + 1; i < y2; i++) {
    gotoxy(x1, i);
    printf("║");
    gotoxy(x2, i);
    printf("║");
  }
  gotoxy(x1, y1);
  printf("╔");
  gotoxy(x2, y1);
  printf("╗");
  gotoxy(x1, y2);
  printf("╚");
  gotoxy(x2, y2);
  printf("╝");
}

void centrarTexto(const char *texto, int y, int colorTexto) {
  // Cuenta caracteres visibles saltando los bytes de continuacion UTF-8
  int visualLen = 0;
  const unsigned char *p = (const unsigned char *)texto;
  while (*p) {
    if ((*p & 0xc0) != 0x80)
      visualLen++;
    p++;
  }
  int ancho = obtenerAnchoConsola();
  int x = (ancho - visualLen) / 2;
  if (x < 0)
    x = 0;
  gotoxy(x, y);
  color(colorTexto, COLOR_FONDO);
  printf("%s", texto);
}

void mostrarMensaje(const char *mensaje, int colorTexto) {
  int ancho = obtenerAnchoConsola();
  int alto = obtenerAltoConsola();
  int yMensaje = alto - 2;

  gotoxy(0, yMensaje);
  color(COLOR_FONDO, COLOR_FONDO);
  for (int i = 0; i < ancho; i++)
    printf(" ");

  centrarTexto(mensaje, yMensaje, colorTexto);
}

void pausar(void) {
  mostrarMensaje("Presione cualquier tecla para continuar...",
                 COLOR_TEXTO_BLANCO);
  getch();
  mostrarMensaje("", COLOR_FONDO);
}

bool leerInput(char *buffer, int longitudMax, bool esPassword) {
  int pos = 0;
  color(COLOR_TEXTO_BLANCO, COLOR_FONDO);

  while (true) {
    int c = getch();
    if (c == 0 || c == 224) {
      // Descarta el segundo byte de teclas especiales (flechas, F1-F12)
      getch();
      continue;
    }
    if (c == TECLA_ESC) {
      return false;
    } else if (c == TECLA_ENTER) {
      buffer[pos] = '\0';
      return true;
    } else if (c == TECLA_BACKSPACE) {
      if (pos > 0) {
        pos--;
        printf("\b \b");
      }
    } else if (pos < longitudMax - 1 && c >= 32 && c <= 126) {
      buffer[pos++] = (char)c;
      if (esPassword)
        printf("*");
      else
        printf("%c", c);
    }
  }
}

bool parsearEntero(const char *texto, int *salida) {
  if (texto[0] == '\0')
    return false;
  char *fin = NULL;
  long valor = strtol(texto, &fin, 10);
  if (*fin != '\0')
    return false;
  *salida = (int)valor;
  return true;
}

bool parsearFloat(const char *texto, float *salida) {
  if (texto[0] == '\0')
    return false;
  char *fin = NULL;
  float valor = strtof(texto, &fin);
  if (*fin != '\0')
    return false;
  *salida = valor;
  return true;
}

/* --- Pantallas y menus --- */

void mostrarSplashScreen(void) {
  int anchoPre = 0, altoPre = 0;
  while (true) {
    int ancho = obtenerAnchoConsola();
    int alto = obtenerAltoConsola();

    if (ancho != anchoPre || alto != altoPre) {
      limpiarPantalla();
      anchoPre = ancho;
      altoPre = alto;

      const char *logo[] = {
          "██╗   ██╗███████╗██████╗  █████╗  ██████╗██████╗ ██╗   ██╗███████╗",
          "██║   ██║██╔════╝██╔══██╗██╔══██╗██╔════╝██╔══██╗██║   ██║╚══███╔╝",
          "██║   ██║█████╗  ██████╔╝███████║██║     ██████╔╝██║   ██║  ███╔╝ ",
          "╚██╗ ██╔╝██╔══╝  ██╔══██╗██╔══██║██║     ██╔══██╗██║   ██║ ███╔╝  ",
          " ╚████╔╝ ███████╗██║  ██║██║  ██║╚██████╗██║  ██║╚██████╔╝███████╗",
          "  ╚═══╝  ╚══════╝╚═╝  ╚═╝╚═╝  ╚═╝ ╚═════╝╚═╝  ╚═╝ ╚═════╝ ╚══════╝",
          "                                                                  ",
          "     ██████╗ ██╗   ██╗ █████╗ ██╗     ██╗████████╗██╗   ██╗       ",
          "    ██╔═══██╗██║   ██║██╔══██╗██║     ██║╚══██╔══╝╚██╗ ██╔╝       ",
          "    ██║   ██║██║   ██║███████║██║     ██║   ██║    ╚████╔╝        ",
          "    ██║▄▄ ██║██║   ██║██╔══██║██║     ██║   ██║     ╚██╔╝         ",
          "    ╚██████╔╝╚██████╔╝██║  ██║███████╗██║   ██║      ██║          ",
          "     ╚══▀▀═╝  ╚═════╝ ╚═╝  ╚═╝╚══════╝╚═╝   ╚═╝      ╚═╝          "};

      int numLineasLogo = 13;
      int yInicio = (alto - (numLineasLogo + 16)) / 2;
      if (yInicio < 2)
        yInicio = 2;

      color(COLOR_TEXTO_PRINCIPAL, COLOR_FONDO);

      if (ancho > 90 && alto > 30) {
        dibujarRecuadro(2, 1, ancho - 3, alto - 2, COLOR_TEXTO_PRINCIPAL);
      }

      for (int i = 0; i < numLineasLogo; i++) {
        int x = ((ancho - 74) / 2) + 4;
        if (x < 0)
          x = 0;
        gotoxy(x, yInicio + i);
        printf("%s", logo[i]);
      }

      centrarTexto("SISTEMA DE GESTION Y CONTROL DE CALIDAD", yInicio + 15,
                   COLOR_TEXTO_BLANCO);

      int yCreditos = yInicio + 17;
      int wMarco = 80;
      if (wMarco > ancho - 4)
        wMarco = ancho - 6;
      int xMarco = (ancho - wMarco) / 2;

      color(COLOR_TEXTO_SECUNDARIO, COLOR_FONDO);
      gotoxy(xMarco, yCreditos);
      for (int k = 0; k < wMarco; k++)
        printf("═");
      centrarTexto("♦ ♦ ♦", yCreditos + 3, COLOR_TEXTO_PRINCIPAL);
      gotoxy(xMarco, yCreditos + 6);
      for (int k = 0; k < wMarco; k++)
        printf("═");

      gotoxy(xMarco, yCreditos + 2);
      printf(">>");
      gotoxy(xMarco + wMarco - 2, yCreditos + 2);
      printf("<<");

      centrarTexto("DESARROLLO POR", yCreditos + 2, COLOR_TEXTO_PRINCIPAL);
      centrarTexto("Alejandro Colchi", yCreditos + 4, COLOR_TEXTO_BLANCO);

      centrarTexto("Presione cualquier tecla para continuar...", alto - 4,
                   COLOR_TEXTO_GRIS);
    }
    if (kbhit()) {
      getch();
      break;
    }
    Sleep(100);
  }
}

void mostrarEncabezado(void) {
  limpiarPantalla();
  int ancho = obtenerAnchoConsola();
  dibujarRecuadro(1, 1, ancho - 2, 5, COLOR_TEXTO_PRINCIPAL);
  centrarTexto("S.A. VERACRUZ", 2, COLOR_TEXTO_PRINCIPAL);
  centrarTexto("SISTEMA DE GESTION DE CALIDAD", 3, COLOR_TEXTO_SECUNDARIO);

  if (strlen(usuarioActual.nombreUsuario) > 0) {
    char usrBuffer[150];
    snprintf(usrBuffer, sizeof(usrBuffer), "Responsable: %s",
             usuarioActual.nombreCompleto);
    int xUsr = ancho - (int)strlen(usrBuffer) - 4;
    if (xUsr < 2)
      xUsr = 2;
    gotoxy(xUsr, 3);
    color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
    printf("%s", usrBuffer);
  }
}

int menuNavegable(const char *titulo, const char *opciones[], int numOpciones) {
  int seleccion = 0;
  int anchoPre = 0, altoPre = 0;

  while (true) {
    int ancho = obtenerAnchoConsola();
    int alto = obtenerAltoConsola();

    int maxLen = 0;
    for (int i = 0; i < numOpciones; i++) {
      int len = (int)strlen(opciones[i]);
      if (len > maxLen)
        maxLen = len;
    }
    int anchoBloque = (maxLen + 15 < 40) ? 40 : maxLen + 15;
    int xMenu = (ancho - anchoBloque) / 2;
    int yBase = 7 + ((alto - 7 - (numOpciones + 4)) / 2);

    if (ancho != anchoPre || alto != altoPre) {
      anchoPre = ancho;
      altoPre = alto;
      mostrarEncabezado();
      centrarTexto(titulo, yBase - 2, COLOR_TEXTO_BLANCO);
      dibujarRecuadro(xMenu, yBase, xMenu + anchoBloque + 2,
                      yBase + numOpciones + 2, COLOR_TEXTO_PRINCIPAL);
      centrarTexto("[Flechas]: Navegar   [Enter]: Seleccionar   [ESC]: Volver",
                   yBase + numOpciones + 4, COLOR_TEXTO_GRIS);
    }

    for (int i = 0; i < numOpciones; i++) {
      gotoxy(xMenu + 1, yBase + i + 1);
      if (i == seleccion)
        color(COLOR_TEXTO_BLANCO, COLOR_TEXTO_PRINCIPAL);
      else
        color(COLOR_TEXTO_BLANCO, COLOR_FONDO);

      int espacios = anchoBloque - (int)strlen(opciones[i]);
      for (int k = 0; k < espacios / 2; k++)
        printf(" ");
      printf("%s", opciones[i]);
      for (int k = 0; k < (espacios - espacios / 2); k++)
        printf(" ");
    }

    while (true) {
      if (kbhit()) {
        int tecla = getch();
        if (tecla == 0 || tecla == 224) {
          tecla = getch();
          if (tecla == TECLA_ARRIBA)
            seleccion = (seleccion <= 0) ? numOpciones - 1 : seleccion - 1;
          else if (tecla == TECLA_ABAJO)
            seleccion = (seleccion >= numOpciones - 1) ? 0 : seleccion + 1;
          break;
        } else if (tecla == TECLA_ENTER) {
          return seleccion;
        } else if (tecla == TECLA_ESC) {
          return -1;
        }
      }
      if (obtenerAnchoConsola() != anchoPre || obtenerAltoConsola() != altoPre)
        break;
      Sleep(50);
    }
  }
}

/* --- Usuarios y autenticacion --- */

bool validarNombreUsuario(const char *usuario) {
  int len = (int)strlen(usuario);
  if (len < 4 || len > 32)
    return false;

  for (int i = 0; i < len; i++) {
    unsigned char ch = (unsigned char)usuario[i];
    if (!islower(ch) && !isdigit(ch))
      return false;
  }
  return true;
}

bool validarContrasena(const char *pass) {
  int len = (int)strlen(pass);
  if (len < 6 || len > 32)
    return false;

  bool tieneMay = false, tieneNum = false;
  for (int i = 0; i < len; i++) {
    unsigned char ch = (unsigned char)pass[i];
    if (isupper(ch))
      tieneMay = true;
    if (isdigit(ch))
      tieneNum = true;
  }
  return (tieneMay && tieneNum);
}

bool existeUsuario(const char *usuario) {
  FILE *f = fopen(FILE_USUARIOS, "rb");
  if (!f)
    return false;

  Usuario u;
  bool existe = false;
  while (fread(&u, sizeof(Usuario), 1, f) == 1) {
    if (strcmp(u.nombreUsuario, usuario) == 0) {
      existe = true;
      break;
    }
  }
  fclose(f);
  return existe;
}

int obtenerSiguienteIdUsuario(void) {
  FILE *f = fopen(FILE_USUARIOS, "rb");
  int id = 1;
  Usuario u;
  if (f) {
    fseek(f, 0, SEEK_END);
    if (ftell(f) >= (long)sizeof(Usuario)) {
      fseek(f, -((long)sizeof(Usuario)), SEEK_END);
      if (fread(&u, sizeof(Usuario), 1, f) == 1)
        id = u.id + 1;
    }
    fclose(f);
  }
  return id;
}

void registrarUsuario(void) {
  mostrarEncabezado();
  centrarTexto("ALTA DE USUARIO", 7, COLOR_TEXTO_PRINCIPAL);
  int xC = (obtenerAnchoConsola() - 110) / 2;
  dibujarRecuadro(xC, 9, xC + 110, 21, COLOR_TEXTO_SECUNDARIO);

  gotoxy(xC + 4, 11);
  color(COLOR_TEXTO_SECUNDARIO, COLOR_FONDO);
  printf("Reglas para el Usuario: 4-32 caracteres, solo minusculas y numeros.");
  gotoxy(xC + 4, 12);
  printf("Reglas para la Contrasena: 6-32 caracteres, al menos 1 mayuscula y 1 "
         "numero.");

  Usuario u;
  memset(&u, 0, sizeof(Usuario));
  u.id = obtenerSiguienteIdUsuario();

  mostrarCursor();
  int xF = xC + 20, yF = 15;
  color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
  gotoxy(xF, yF);
  printf("Usuario: ");
  gotoxy(xF, yF + 2);
  printf("Contrasena: ");
  gotoxy(xF, yF + 4);
  printf("Nombre y Apellido: ");

  while (true) {
    gotoxy(xF + 9, yF);
    printf("                                  ");
    gotoxy(xF + 9, yF);
    if (!leerInput(u.nombreUsuario, 33, false)) {
      ocultarCursor();
      return;
    }
    if (!validarNombreUsuario(u.nombreUsuario)) {
      mostrarMensaje("Usuario invalido (ver reglas).", COLOR_TEXTO_SECUNDARIO);
      continue;
    }
    if (existeUsuario(u.nombreUsuario)) {
      mostrarMensaje("Ese nombre de usuario ya existe.", COLOR_TEXTO_ROJO);
      continue;
    }
    break;
  }

  mostrarMensaje("", COLOR_FONDO);
  while (true) {
    gotoxy(xF + 12, yF + 2);
    printf("                                  ");
    gotoxy(xF + 12, yF + 2);
    if (!leerInput(u.contrasena, 33, true)) {
      ocultarCursor();
      return;
    }
    if (validarContrasena(u.contrasena))
      break;
    mostrarMensaje("Contrasena insegura (ver reglas).", COLOR_TEXTO_SECUNDARIO);
  }

  mostrarMensaje("", COLOR_FONDO);
  while (true) {
    gotoxy(xF + 19, yF + 4);
    printf("                                  ");
    gotoxy(xF + 19, yF + 4);
    if (!leerInput(u.nombreCompleto, 100, false)) {
      ocultarCursor();
      return;
    }
    if (strlen(u.nombreCompleto) > 0)
      break;
    mostrarMensaje("El nombre no puede estar vacio.", COLOR_TEXTO_SECUNDARIO);
  }

  ocultarCursor();

  FILE *f = fopen(FILE_USUARIOS, "ab");
  if (!f)
    f = fopen(FILE_USUARIOS, "wb");
  if (f) {
    fwrite(&u, sizeof(Usuario), 1, f);
    fclose(f);
    mostrarMensaje("Exito: Usuario registrado.", COLOR_TEXTO_PRINCIPAL);
  } else {
    mostrarMensaje("Error al guardar el usuario.", COLOR_TEXTO_ROJO);
  }
  getch();
}

bool iniciarSesion(void) {
  mostrarEncabezado();
  centrarTexto("INICIO DE SESION", 7, COLOR_TEXTO_PRINCIPAL);
  char user[33], pass[33];
  mostrarCursor();
  int xC = (obtenerAnchoConsola() - 58) / 2;
  dibujarRecuadro(xC, 10, xC + 58, 16, COLOR_TEXTO_PRINCIPAL);

  gotoxy(xC + 5, 12);
  color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
  printf("Usuario: ");
  if (!leerInput(user, 33, false)) {
    ocultarCursor();
    return false;
  }

  gotoxy(xC + 5, 14);
  color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
  printf("Contrasena: ");
  if (!leerInput(pass, 33, true)) {
    ocultarCursor();
    return false;
  }

  ocultarCursor();

  FILE *f = fopen(FILE_USUARIOS, "rb");
  if (!f) {
    mostrarMensaje("Error: No existen usuarios.", COLOR_TEXTO_SECUNDARIO);
    getch();
    return false;
  }

  Usuario u;
  bool encontrado = false;
  while (fread(&u, sizeof(Usuario), 1, f) == 1) {
    if (strcmp(u.nombreUsuario, user) == 0 && strcmp(u.contrasena, pass) == 0) {
      usuarioActual = u;
      encontrado = true;
      break;
    }
  }
  fclose(f);

  if (encontrado) {
    mostrarMensaje("Bienvenido!", COLOR_TEXTO_PRINCIPAL);
    getch();
    return true;
  }
  mostrarMensaje("Error: Credenciales incorrectas.", COLOR_TEXTO_SECUNDARIO);
  getch();
  return false;
}

void menuAcceso(void) {
  const char *op[] = {"INICIO DE SESION", "REGISTRARSE", "SALIR"};
  while (true) {
    int s = menuNavegable("AUTENTICACION", op, 3);
    if (s == 0) {
      if (iniciarSesion())
        menuPrincipal();
    } else if (s == 1) {
      registrarUsuario();
    } else {
      break;
    }
  }
}

/* --- CRUD de analisis (archivos binarios) --- */

int calcularEstado(float ph, float acidez, bool inocuidad) {
  if (!inocuidad)
    return ESTADO_BLOQUEADO;
  bool phOk = (ph >= 2.2f && ph <= 2.8f);
  bool acOk = (acidez >= 40.0f && acidez <= 48.0f);
  return (phOk && acOk) ? ESTADO_APROBADO : ESTADO_REPROCESAR;
}

bool existeLoteActivo(int idLote) {
  FILE *f = fopen(FILE_ANALISIS, "rb");
  if (!f)
    return false;

  RegistroCalidad r;
  bool existe = false;
  while (fread(&r, sizeof(RegistroCalidad), 1, f) == 1) {
    if (r.idLote == idLote && r.activo) {
      existe = true;
      break;
    }
  }
  fclose(f);
  return existe;
}

void crearArchivoAnalisis(void) {
  mostrarEncabezado();
  centrarTexto("FORMATEO DE BASE DE DATOS", 7, COLOR_TEXTO_SECUNDARIO);
  mostrarMensaje("Confirmar limpieza total del archivo? (s/n)",
                 COLOR_TEXTO_SECUNDARIO);
  char b[2];
  if (!leerInput(b, 2, false))
    return;
  if (tolower((unsigned char)b[0]) == 's') {
    FILE *f = fopen(FILE_ANALISIS, "wb");
    if (f) {
      fclose(f);
      mostrarMensaje("Base de datos reiniciada.", COLOR_TEXTO_PRINCIPAL);
    } else {
      mostrarMensaje("Error al reiniciar el archivo.", COLOR_TEXTO_ROJO);
    }
  }
  getch();
}

void ayudaContextual(const char *texto, int colorTexto) {
  int x = (obtenerAnchoConsola() / 2) + 12, y = 8, w = 40, h = 8;
  dibujarRecuadro(x, y, x + w, y + h, COLOR_TEXTO_GRIS);

  // Limpia el interior para que no queden restos del mensaje anterior
  color(COLOR_FONDO, COLOR_FONDO);
  for (int fila = y + 1; fila < y + h; fila++) {
    gotoxy(x + 1, fila);
    for (int col = 1; col < w; col++)
      printf(" ");
  }

  gotoxy(x + 2, y);
  color(COLOR_TEXTO_GRIS, COLOR_FONDO);
  printf(" AYUDA ");
  color(colorTexto, COLOR_FONDO);

  int len = (int)strlen(texto);
  int maxLinea = w - 4;
  gotoxy(x + 2, y + 2);
  if (len <= maxLinea) {
    printf("%s", texto);
  } else {
    int corte = maxLinea;
    while (corte > 0 && texto[corte] != ' ')
      corte--;
    if (corte == 0)
      corte = maxLinea;
    printf("%.*s", corte, texto);
    gotoxy(x + 2, y + 3);
    const char *resto = texto + corte;
    if (*resto == ' ')
      resto++;
    printf("%.*s", maxLinea, resto);
  }
}

void grabarAnalisis(void) {
  mostrarEncabezado();
  centrarTexto("NUEVO ANALISIS DE CALIDAD", 6, COLOR_TEXTO_PRINCIPAL);
  RegistroCalidad r;
  char b[50];
  int x = (obtenerAnchoConsola() / 2) - 50;
  dibujarRecuadro(x, 8, x + 55, 22, COLOR_TEXTO_PRINCIPAL);

  color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
  gotoxy(x + 4, 10);
  printf("ID Lote: ");
  gotoxy(x + 4, 12);
  printf("Producto: ");
  gotoxy(x + 4, 14);
  printf("pH: ");
  gotoxy(x + 4, 16);
  printf("Acidez: ");
  gotoxy(x + 4, 18);
  printf("Inocuidad: ");

  mostrarCursor();

  ayudaContextual("ID unico de trazabilidad (entero positivo).",
                  COLOR_TEXTO_SECUNDARIO);
  while (true) {
    gotoxy(x + 13, 10);
    printf("               ");
    gotoxy(x + 13, 10);
    if (!leerInput(b, 10, false)) {
      ocultarCursor();
      return;
    }
    if (!parsearEntero(b, &r.idLote) || r.idLote <= 0) {
      mostrarMensaje("Ingrese un ID numerico positivo.", COLOR_TEXTO_ROJO);
      continue;
    }
    if (existeLoteActivo(r.idLote)) {
      mostrarMensaje("Ya existe un lote activo con ese ID.", COLOR_TEXTO_ROJO);
      continue;
    }
    break;
  }
  mostrarMensaje("", COLOR_FONDO);

  ayudaContextual("1: Jugo / 2: Aceite Esencial.", COLOR_TEXTO_SECUNDARIO);
  while (true) {
    gotoxy(x + 14, 12);
    printf("               ");
    gotoxy(x + 14, 12);
    if (!leerInput(b, 5, false)) {
      ocultarCursor();
      return;
    }
    if (parsearEntero(b, &r.tipoProducto) &&
        (r.tipoProducto == 1 || r.tipoProducto == 2))
      break;
    mostrarMensaje("Producto invalido. Use 1 (Jugo) o 2 (Aceite).",
                   COLOR_TEXTO_ROJO);
  }
  mostrarMensaje("", COLOR_FONDO);

  ayudaContextual("Escala 0.0-14.0. Optimo: 2.2-2.8", COLOR_TEXTO_SECUNDARIO);
  while (true) {
    gotoxy(x + 8, 14);
    printf("               ");
    gotoxy(x + 8, 14);
    if (!leerInput(b, 10, false)) {
      ocultarCursor();
      return;
    }
    if (parsearFloat(b, &r.ph) && r.ph >= 0.0f && r.ph <= 14.0f)
      break;
    mostrarMensaje("pH invalido. Debe estar entre 0.0 y 14.0.",
                   COLOR_TEXTO_ROJO);
  }
  mostrarMensaje("", COLOR_FONDO);

  ayudaContextual("Porcentaje de acidez (0-100). Optimo: 40-48",
                  COLOR_TEXTO_SECUNDARIO);
  while (true) {
    gotoxy(x + 12, 16);
    printf("               ");
    gotoxy(x + 12, 16);
    if (!leerInput(b, 10, false)) {
      ocultarCursor();
      return;
    }
    if (parsearFloat(b, &r.acidez) && r.acidez >= 0.0f && r.acidez <= 100.0f)
      break;
    mostrarMensaje("Acidez invalida. Debe estar entre 0 y 100.",
                   COLOR_TEXTO_ROJO);
  }
  mostrarMensaje("", COLOR_FONDO);

  ayudaContextual("Cumple fitosanitario? (1:Si / 0:No).",
                  COLOR_TEXTO_SECUNDARIO);
  int inoVal = 0;
  while (true) {
    gotoxy(x + 15, 18);
    printf("               ");
    gotoxy(x + 15, 18);
    if (!leerInput(b, 5, false)) {
      ocultarCursor();
      return;
    }
    if (parsearEntero(b, &inoVal) && (inoVal == 0 || inoVal == 1))
      break;
    mostrarMensaje("Valor invalido. Ingrese 1 (Si) o 0 (No).",
                   COLOR_TEXTO_ROJO);
  }
  ocultarCursor();

  r.inocuidad = (inoVal == 1);
  r.estado = calcularEstado(r.ph, r.acidez, r.inocuidad);
  r.activo = true;

  FILE *f = fopen(FILE_ANALISIS, "ab");
  if (f) {
    fwrite(&r, sizeof(RegistroCalidad), 1, f);
    fclose(f);
    mostrarMensaje("Registro Guardado.", COLOR_TEXTO_PRINCIPAL);
  } else {
    mostrarMensaje("Error al guardar el registro.", COLOR_TEXTO_ROJO);
  }
  getch();
}

void bajaLogicaAnalisis(void) {
  mostrarEncabezado();
  centrarTexto("BORRADO LOGICO", 6, COLOR_TEXTO_PRINCIPAL);
  char b[15];
  mostrarCursor();
  int an = obtenerAnchoConsola();
  gotoxy(an / 2 - 15, 8);
  color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
  printf("ID a dar de baja: ");
  if (!leerInput(b, 10, false)) {
    ocultarCursor();
    return;
  }
  ocultarCursor();

  int id = 0;
  if (!parsearEntero(b, &id) || id <= 0) {
    mostrarMensaje("ID invalido.", COLOR_TEXTO_ROJO);
    getch();
    return;
  }

  FILE *f = fopen(FILE_ANALISIS, "r+b");
  if (!f) {
    mostrarMensaje("Archivo vacio o inexistente.", COLOR_TEXTO_SECUNDARIO);
    getch();
    return;
  }

  RegistroCalidad r;
  bool ok = false;
  while (fread(&r, sizeof(RegistroCalidad), 1, f) == 1) {
    if (r.idLote == id && r.activo) {
      r.activo = false;
      fseek(f, -((long)sizeof(RegistroCalidad)), SEEK_CUR);
      fwrite(&r, sizeof(RegistroCalidad), 1, f);
      ok = true;
      break;
    }
  }
  fclose(f);
  mostrarMensaje(ok ? "Lote dado de baja (Logicamente)." : "No encontrado.",
                 ok ? COLOR_TEXTO_PRINCIPAL : COLOR_TEXTO_ROJO);
  getch();
}

void bajaFisicaAnalisis(void) {
  mostrarEncabezado();
  centrarTexto("PURGA DEFINITIVA", 7, COLOR_TEXTO_PRINCIPAL);
  mostrarMensaje("Eliminar registros inactivos definitivamente? (s/n)",
                 COLOR_TEXTO_SECUNDARIO);
  char b[2];
  if (!leerInput(b, 2, false))
    return;

  if (tolower((unsigned char)b[0]) == 's') {
    FILE *o = fopen(FILE_ANALISIS, "rb");
    if (!o) {
      mostrarMensaje("No existe el archivo de analisis.",
                     COLOR_TEXTO_SECUNDARIO);
      getch();
      return;
    }
    FILE *t = fopen(TEMP_ANALISIS, "wb");
    if (!t) {
      fclose(o);
      mostrarMensaje("Error al crear el archivo temporal.", COLOR_TEXTO_ROJO);
      getch();
      return;
    }

    RegistroCalidad r;
    while (fread(&r, sizeof(RegistroCalidad), 1, o) == 1) {
      if (r.activo)
        fwrite(&r, sizeof(RegistroCalidad), 1, t);
    }
    fclose(o);
    fclose(t);

    if (remove(FILE_ANALISIS) == 0 && rename(TEMP_ANALISIS, FILE_ANALISIS) == 0)
      mostrarMensaje("Purga terminada.", COLOR_TEXTO_PRINCIPAL);
    else
      mostrarMensaje("Error al reemplazar el archivo.", COLOR_TEXTO_ROJO);
  }
  getch();
}

void modificarAnalisis(void) {
  mostrarEncabezado();
  centrarTexto("MODIFICACION DE LOTE", 6, COLOR_TEXTO_PRINCIPAL);
  int an = obtenerAnchoConsola();
  char b[50];
  mostrarCursor();
  gotoxy(an / 2 - 15, 8);
  color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
  printf("ID Lote: ");
  if (!leerInput(b, 10, false)) {
    ocultarCursor();
    return;
  }

  int id = 0;
  if (!parsearEntero(b, &id) || id <= 0) {
    ocultarCursor();
    mostrarMensaje("ID invalido.", COLOR_TEXTO_ROJO);
    getch();
    return;
  }

  FILE *f = fopen(FILE_ANALISIS, "r+b");
  if (!f) {
    ocultarCursor();
    mostrarMensaje("Archivo vacio o inexistente.", COLOR_TEXTO_SECUNDARIO);
    getch();
    return;
  }

  RegistroCalidad r;
  bool encontrado = false;
  while (fread(&r, sizeof(RegistroCalidad), 1, f) == 1) {
    if (r.idLote == id && r.activo) {
      encontrado = true;
      mostrarEncabezado();
      centrarTexto("MODIFICACION", 6, COLOR_TEXTO_PRINCIPAL);
      dibujarRecuadro(an / 2 - 35, 9, an / 2 + 35, 23, COLOR_TEXTO_SECUNDARIO);

      gotoxy(an / 2 - 30, 11);
      color(COLOR_TEXTO_GRIS, COLOR_FONDO);
      printf("Actual:");
      color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
      printf(" ID:%d PH:%.2f AC:%.1f%% IN:%d", r.idLote, r.ph, r.acidez,
             r.inocuidad);

      gotoxy(an / 2 - 30, 14);
      printf("pH (Enter=Mantener): ");
      gotoxy(an / 2 - 30, 16);
      printf("Acidez (Enter=Mantener): ");
      gotoxy(an / 2 - 30, 18);
      printf("Inocuidad (1=Si, 0=No, Enter=Mantener): ");

      while (true) {
        gotoxy(an / 2 - 9, 14);
        printf("               ");
        gotoxy(an / 2 - 9, 14);
        if (!leerInput(b, 10, false)) {
          fclose(f);
          ocultarCursor();
          return;
        }
        if (b[0] == '\0')
          break;
        float nuevoPh = 0.0f;
        if (parsearFloat(b, &nuevoPh) && nuevoPh >= 0.0f && nuevoPh <= 14.0f) {
          r.ph = nuevoPh;
          break;
        }
        mostrarMensaje("pH invalido (0.0 a 14.0).", COLOR_TEXTO_ROJO);
      }
      mostrarMensaje("", COLOR_FONDO);

      while (true) {
        gotoxy(an / 2 - 5, 16);
        printf("               ");
        gotoxy(an / 2 - 5, 16);
        if (!leerInput(b, 10, false)) {
          fclose(f);
          ocultarCursor();
          return;
        }
        if (b[0] == '\0')
          break;
        float nuevaAcidez = 0.0f;
        if (parsearFloat(b, &nuevaAcidez) && nuevaAcidez >= 0.0f &&
            nuevaAcidez <= 100.0f) {
          r.acidez = nuevaAcidez;
          break;
        }
        mostrarMensaje("Acidez invalida (0 a 100).", COLOR_TEXTO_ROJO);
      }
      mostrarMensaje("", COLOR_FONDO);

      while (true) {
        gotoxy(an / 2 + 10, 18);
        printf("          ");
        gotoxy(an / 2 + 10, 18);
        if (!leerInput(b, 5, false)) {
          fclose(f);
          ocultarCursor();
          return;
        }
        if (b[0] == '\0')
          break;
        int nuevaIno = 0;
        if (parsearEntero(b, &nuevaIno) && (nuevaIno == 0 || nuevaIno == 1)) {
          r.inocuidad = (nuevaIno == 1);
          break;
        }
        mostrarMensaje("Inocuidad invalida (1 o 0).", COLOR_TEXTO_ROJO);
      }

      r.estado = calcularEstado(r.ph, r.acidez, r.inocuidad);
      fseek(f, -((long)sizeof(RegistroCalidad)), SEEK_CUR);
      fwrite(&r, sizeof(RegistroCalidad), 1, f);
      break;
    }
  }

  fclose(f);
  ocultarCursor();
  mostrarMensaje(encontrado ? "Modificado con exito." : "ID no hallado.",
                 encontrado ? COLOR_TEXTO_PRINCIPAL : COLOR_TEXTO_ROJO);
  getch();
}

void listarAnalisisArchivo(void) {
  mostrarEncabezado();
  centrarTexto("LOTES EN BASE DE DATOS", 7, COLOR_TEXTO_PRINCIPAL);
  FILE *f = fopen(FILE_ANALISIS, "rb");
  if (!f) {
    mostrarMensaje("Archivo vacio.", COLOR_TEXTO_SECUNDARIO);
    getch();
    return;
  }

  RegistroCalidad r;
  int y = 9;
  int xS = (obtenerAnchoConsola() - 74) / 2;
  color(COLOR_TEXTO_PRINCIPAL, COLOR_FONDO);
  gotoxy(xS, y++);
  printf("╔══════╦══════════════╦══════════╦══════════╦═══════════════╦══════"
         "════╗");
  gotoxy(xS, y++);
  printf("║ ID   ║ PRODUCTO     ║ PH       ║ ACIDEZ   ║ ESTADO        ║ "
         "COND.    ║");
  gotoxy(xS, y++);
  printf("╠══════╬══════════════╬══════════╬══════════╬═══════════════╬══════"
         "════╣");

  while (fread(&r, sizeof(RegistroCalidad), 1, f) == 1) {
    color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
    gotoxy(xS, y);
    printf("║ %-5d║ %-12s ║ %-8.2f ║ %-7.1f%% ║", r.idLote,
           (r.tipoProducto == 1 ? "JUGO" : "ACEITE"), r.ph, r.acidez);
    if (r.estado == ESTADO_APROBADO) {
      color(COLOR_TEXTO_CYAN, COLOR_FONDO);
      printf(" APROBADO      ");
    } else if (r.estado == ESTADO_REPROCESAR) {
      color(COLOR_TEXTO_SECUNDARIO, COLOR_FONDO);
      printf(" REPROCESAR    ");
    } else {
      color(COLOR_TEXTO_ROJO, COLOR_FONDO);
      printf(" BLOQUEADO     ");
    }
    color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
    printf("║ %-8s ║", r.activo ? "ACTIVO" : "BAJA");
    y++;

    if (y > obtenerAltoConsola() - 4) {
      pausar();
      mostrarEncabezado();
      centrarTexto("LOTES EN BASE DE DATOS", 7, COLOR_TEXTO_PRINCIPAL);
      y = 9;
      color(COLOR_TEXTO_PRINCIPAL, COLOR_FONDO);
      gotoxy(xS, y++);
      printf("╔══════╦══════════════╦══════════╦══════════╦═══════════════╦══════"
             "════╗");
      gotoxy(xS, y++);
      printf("║ ID   ║ PRODUCTO     ║ PH       ║ ACIDEZ   ║ ESTADO        ║ "
             "COND.    ║");
      gotoxy(xS, y++);
      printf("╠══════╬══════════════╬══════════╬══════════╬═══════════════╬══════"
             "════╣");
    }
  }

  color(COLOR_TEXTO_PRINCIPAL, COLOR_FONDO);
  gotoxy(xS, y);
  printf("╚══════╩══════════════╩══════════╩══════════╩═══════════════╩══════"
         "════╝");
  fclose(f);
  getch();
}

void consultarAnalisis(void) {
  mostrarEncabezado();
  char b[10];
  mostrarCursor();
  int an = obtenerAnchoConsola();
  gotoxy(an / 2 - 10, 8);
  color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
  printf("ID: ");
  if (!leerInput(b, 10, false)) {
    ocultarCursor();
    return;
  }
  ocultarCursor();

  int id = 0;
  if (!parsearEntero(b, &id) || id <= 0) {
    mostrarMensaje("ID invalido.", COLOR_TEXTO_ROJO);
    getch();
    return;
  }

  mostrarEncabezado();
  centrarTexto("BUSQUEDA EN BASE DE DATOS", 6, COLOR_TEXTO_PRINCIPAL);
  FILE *f = fopen(FILE_ANALISIS, "rb");
  if (!f) {
    mostrarMensaje("Archivo vacio o inexistente.", COLOR_TEXTO_SECUNDARIO);
    getch();
    return;
  }

  RegistroCalidad r;
  bool encontrado = false;
  while (fread(&r, sizeof(RegistroCalidad), 1, f) == 1) {
    if (r.idLote == id && r.activo) {
      int xF = (an - 60) / 2, yF = 10;
      dibujarRecuadro(xF, yF, xF + 60, yF + 12, COLOR_TEXTO_PRINCIPAL);
      color(COLOR_TEXTO_SECUNDARIO, COLOR_FONDO);
      gotoxy(xF + 2, yF + 2);
      printf("FICHA TECNICA - LOTE #%d", id);

      color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
      gotoxy(xF + 4, yF + 5);
      printf("Producto: %s", (r.tipoProducto == 1 ? "Jugo" : "Aceite"));
      gotoxy(xF + 4, yF + 6);
      printf("Inocuidad: %s", r.inocuidad ? "OK" : "RIESGO");
      gotoxy(xF + 32, yF + 5);
      printf("pH:      %.2f", r.ph);
      gotoxy(xF + 32, yF + 6);
      printf("Acidez:  %.1f%%", r.acidez);
      gotoxy(xF + 4, yF + 10);
      printf("RESULTADO: ");

      if (r.estado == ESTADO_APROBADO) {
        color(COLOR_TEXTO_CYAN, COLOR_FONDO);
        printf("APROBADO");
      } else if (r.estado == ESTADO_REPROCESAR) {
        color(COLOR_TEXTO_SECUNDARIO, COLOR_FONDO);
        printf("REPROCESAR");
      } else {
        color(COLOR_TEXTO_ROJO, COLOR_FONDO);
        printf("BLOQUEADO");
      }
      encontrado = true;
      break;
    }
  }
  fclose(f);
  if (!encontrado)
    mostrarMensaje("Error: ID no encontrado.", COLOR_TEXTO_ROJO);
  getch();
}

/* --- Lista enlazada (gestion de riesgos en RAM) --- */

void crearYMostrarEstructuraDinamica(NodoCalidad **lG) {
  liberarLista(lG);
  FILE *f = fopen(FILE_ANALISIS, "rb");
  if (!f) {
    mostrarMensaje("No hay archivo de analisis para cargar.",
                   COLOR_TEXTO_SECUNDARIO);
    getch();
    return;
  }

  RegistroCalidad r;
  int cant = 0;
  while (fread(&r, sizeof(RegistroCalidad), 1, f) == 1) {
    if (r.activo) {
      NodoCalidad *n = crearNodo(r);
      if (!n) {
        fclose(f);
        liberarLista(lG);
        mostrarMensaje("Error: Memoria insuficiente.", COLOR_TEXTO_ROJO);
        getch();
        return;
      }
      insertarOrdenado(lG, n);
      cant++;
    }
  }
  fclose(f);

  char m[100];
  snprintf(m, sizeof(m), "Atencion: Se cargaron %d registros a la RAM.", cant);
  mostrarMensaje(m, COLOR_TEXTO_PRINCIPAL);
  getch();
}

void insertarOrdenado(NodoCalidad **c, NodoCalidad *n) {
  if (*c == NULL) {
    *c = n;
    return;
  }

  NodoCalidad *act = *c, *ant = NULL;
  while (act != NULL) {
    // Mayor estado (3 = Bloqueado) queda primero; ante empate, mayor acidez
    if (n->datos.estado > act->datos.estado)
      break;
    if (n->datos.estado == act->datos.estado &&
        n->datos.acidez > act->datos.acidez)
      break;
    ant = act;
    act = act->siguiente;
  }

  if (ant == NULL) {
    n->siguiente = *c;
    *c = n;
  } else {
    ant->siguiente = n;
    n->siguiente = act;
  }
}

NodoCalidad *crearNodo(RegistroCalidad r) {
  NodoCalidad *n = (NodoCalidad *)malloc(sizeof(NodoCalidad));
  if (n == NULL)
    return NULL;
  n->datos = r;
  n->siguiente = NULL;
  return n;
}

void mostrarLista(NodoCalidad *c) {
  mostrarEncabezado();
  centrarTexto("ESTRUCTURA DINAMICA - ANALISIS DE RIESGOS", 7,
               COLOR_TEXTO_PRINCIPAL);
  if (!c) {
    mostrarMensaje("Informacion: La RAM esta vacia. Cargue datos primero.",
                   COLOR_TEXTO_SECUNDARIO);
    getch();
    return;
  }

  int y = 10;
  int xS = (obtenerAnchoConsola() - 62) / 2;
  color(COLOR_TEXTO_PRINCIPAL, COLOR_FONDO);
  gotoxy(xS, y++);
  printf("╔══════╦══════════════╦══════════╦══════════╦═══════════════╗");
  gotoxy(xS, y++);
  printf("║ ID   ║ PRODUCTO     ║ PH       ║ ACIDEZ   ║ ESTADO        ║");
  gotoxy(xS, y++);
  printf("╠══════╬══════════════╬══════════╬══════════╬═══════════════╣");

  while (c) {
    color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
    gotoxy(xS, y++);
    printf("║ %-5d║ %-12s ║ %-8.2f ║ %-7.1f%% ║ ", c->datos.idLote,
           (c->datos.tipoProducto == 1 ? "JUGO" : "ACEITE"), c->datos.ph,
           c->datos.acidez);

    const char *st;
    int cl;
    if (c->datos.estado == ESTADO_BLOQUEADO) {
      cl = COLOR_TEXTO_ROJO;
      st = "BLOQUEADO";
    } else if (c->datos.estado == ESTADO_REPROCESAR) {
      cl = COLOR_TEXTO_SECUNDARIO;
      st = "REPROCESAR";
    } else {
      cl = COLOR_TEXTO_CYAN;
      st = "APROBADO";
    }
    color(cl, COLOR_FONDO);
    printf("%-13s", st);
    color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
    printf(" ║");
    c = c->siguiente;

    if (c && y > obtenerAltoConsola() - 4) {
      pausar();
      mostrarEncabezado();
      centrarTexto("ESTRUCTURA DINAMICA - ANALISIS DE RIESGOS", 7,
                   COLOR_TEXTO_PRINCIPAL);
      y = 10;
      color(COLOR_TEXTO_PRINCIPAL, COLOR_FONDO);
      gotoxy(xS, y++);
      printf("╔══════╦══════════════╦══════════╦══════════╦═══════════════╗");
      gotoxy(xS, y++);
      printf("║ ID   ║ PRODUCTO     ║ PH       ║ ACIDEZ   ║ ESTADO        ║");
      gotoxy(xS, y++);
      printf("╠══════╬══════════════╬══════════╬══════════╬═══════════════╣");
    }
  }

  color(COLOR_TEXTO_PRINCIPAL, COLOR_FONDO);
  gotoxy(xS, y);
  printf("╚══════╩══════════════╩══════════╩══════════╩═══════════════╝");
  pausar();
}

void liberarLista(NodoCalidad **c) {
  NodoCalidad *a;
  while (*c) {
    a = *c;
    *c = (*c)->siguiente;
    free(a);
  }
}

/* --- Menu principal --- */

void menuPrincipal(void) {
  const char *op[] = {"CREAR ARCHIVO (RESET)",
                      "GRABAR LOTE (ALTA)",
                      "BAJA LOGICA",
                      "BAJA FISICA (PURGA)",
                      "MODIFICACION TECNICA",
                      "LISTADO GENERAL",
                      "CONSULTA POR ID",
                      "CREAR ESTRUCTURA (RAM)",
                      "MOSTRAR GESTION RIESGOS",
                      "SALIR"};
  NodoCalidad *lC = NULL;
  while (true) {
    int s = menuNavegable("MENU DE GESTION OPERATIVA", op, 10);
    if (s == 0)
      crearArchivoAnalisis();
    else if (s == 1)
      grabarAnalisis();
    else if (s == 2)
      bajaLogicaAnalisis();
    else if (s == 3)
      bajaFisicaAnalisis();
    else if (s == 4)
      modificarAnalisis();
    else if (s == 5)
      listarAnalisisArchivo();
    else if (s == 6)
      consultarAnalisis();
    else if (s == 7)
      crearYMostrarEstructuraDinamica(&lC);
    else if (s == 8)
      mostrarLista(lC);
    else
      break;
  }
  liberarLista(&lC);
  mostrarDespedida();
}

void mostrarDespedida(void) {
  color(COLOR_TEXTO_BLANCO, COLOR_FONDO);
  limpiarPantalla();
  centrarTexto("S.A. VERACRUZ - SESION FINALIZADA CORRECTAMENTE",
               obtenerAltoConsola() / 2, COLOR_TEXTO_PRINCIPAL);
  Sleep(2000);
}
