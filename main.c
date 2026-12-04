/*******************************************************************************/
/*           Programación para mecatrónicos                                    */
/*  Nombre:    Layla Garcia                                                    */
/*  Matricula: 2026-0288                                                       https://github.com/LMiche-coding/Cronometro---Proyecto-Final*/
/*  Seccion:   Miercoles                                                       */
/*  Practica:  proyecto final                                                  */
/*  Fecha:     7/12/2026                                                       */                       
/* Link Practica: https://github.com/LMiche-coding/Cronometro---Proyecto-Final */
/*******************************************************************************/
/******************************************************************************//*
   *
   * @brief funcion principal. 
   *        
   * @param[in] recive ninguno 
   *
   * @return devuelve un entero que puede ser utilizado como indicador de error
   *
   * @Pass/ Fail criteria:  none.
*****************************************************************************/

#include "sqlite3.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <conio.h>
//#incluse <ncurses.h>
//#icclude <curses.h>

#define DB_FILE "crono.db"

// unas vainas que no entiendo 
static void leer_linea(const char *msg, char *buf, size_t n){
    printf("%s", msg);
    fflush(stdout); 
    if (!fgets(buf, (int)n, stdin)) {buf[0] = '\0'; return; }
    buf[strcspn(buf, "\r\n")] = '\0'; 
}

static int leer_entero(const char *msg) {
    char buf[32]; 
    leer_linea(msg, buf, sizeof buf); 
    return atoi(buf); 
}


// base de datos  

int callback(void *NotUsed, int argc, char **argv, char **azColName) {
    return 0; 
}

// creando tablas tecnico y equipos 
static int crear_tabla(sqlite3 *db){
    const char *sql = 
    "CREATE TABLE IF NOT EXISTS tecnico ("
    "id 	INTEGER PRIMARY KEY AUTOINCREMENT," 
    "nombre 	TEXT," 
    "apellido 	TEXT"
    ");"

    "CREATE TABLE IF NOT EXISTS equipos ("
    "id 	INTEGER PRIMARY KEY AUTOINCREMENT,"
    "nombre 	TEXT," 
    "frecuencia TEXT NOT NULL,"
    "p_fecha 	TEXT NOT NULL,"
    "tec_id	INTEGER NOT NULL,"
    "FOREIGN KEY (tec_id) REFERENCES tecnico(id)"
    ");"

    "CREATE TABLE IF NOT EXISTS registros ("
    "id 	INTEGER PRIMARY KEY AUTOINCREMENT,"
    "equipo_id 	INTEGER NOT NULL,"
    "fecha	TEXT NOT NULL,"
    "FOREIGN KEY (equipo_id) REFERENCES equipos(id)"
    ");";     

    char *err_msg = 0; 

     int rc = sqlite3_exec(db, sql, 0, 0, &err_msg);
    
     if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprintf(stderr, "ERROR SQL: %s\n", err_msg); 
        sqlite3_free(err_msg); 
        sqlite3_close(db);  

        return 1; //"return one for sadness" 
    }
}

// INSERTAR DATOS EN LAS TABLAS TECNICO y EQUIPOS

static void insert_datos(sqlite3 *db){
    char nombre[100], frecuencia[16], fecha[16]; 
    leer_linea("Nombre: ", nombre, sizeof nombre);
    leer_linea("Frecuencia: ",frecuencia, sizeof frecuencia); 
    leer_linea("Fecha: ", fecha, sizeof fecha); 
    int tec_id = leer_entero("Id del tecnico: ");     

    sqlite3_stmt *st; 
    const char *sql = "INSERT INTO equipos (nombre, frecuencia, p_fecha, tec_id) VALUES (?,?,?,?);";
         
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK){
	fprintf(stderr, "prepare: %s\n", sqlite3_errmsg(db)); 
	return; 
    }

    sqlite3_bind_text(st, 1, nombre, -1, SQLITE_TRANSIENT);  
    sqlite3_bind_text(st, 2, frecuencia, -1, SQLITE_TRANSIENT);  
    sqlite3_bind_text(st, 3, fecha, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(st, 4, tec_id);

    if (sqlite3_step(st) == SQLITE_DONE)
	printf("Insertado con id = %lld\n", (long long)sqlite3_last_insert_rowid(db));
    else
	fprintf(stderr, "ERROR: %s\n", sqlite3_errmsg(db));

    sqlite3_finalize(st); 
}

static void insert_tec(sqlite3 *db){ 
    char nombre[64], apellido[64]; 
    leer_linea("Nombre: ", nombre, sizeof nombre);
    leer_linea("Apellido: ",apellido, sizeof apellido); 

    sqlite3_stmt *st; 
    const char *sql = "INSERT INTO tecnico (nombre, apellido) VALUES (?,?)";
         
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK){
	fprintf(stderr, "prepare: %s\n", sqlite3_errmsg(db)); 
	return; 
    }

    sqlite3_bind_text(st, 1, nombre, -1, SQLITE_TRANSIENT);  
    sqlite3_bind_text(st, 2, apellido, -1, SQLITE_TRANSIENT);  

    if (sqlite3_step(st) == SQLITE_DONE)
	printf("Insertado con id = %lld\n", (long long)sqlite3_last_insert_rowid(db));
    else
	fprintf(stderr, "ERROR: %s\n", sqlite3_errmsg(db));

    sqlite3_finalize(st); 

}

// ACTUALIZAR TABLAR 

static void actualizar_tec(sqlite3 *db){
    int id = leer_entero("ID a modificar"); 
    char nombre[64], apellido[64]; 
    leer_linea("Nuevo nombre: ", nombre, sizeof nombre);
    leer_linea("Nuevo apellido: ",apellido, sizeof apellido); 

    sqlite3_stmt *st; 
    sqlite3_prepare_v2()(db, "UPDATE tecnico SET nombre = ?, apellido = ? WHERE id = ?;", -1, &st, NULL);
    
    sqlite3_bind_text(st, 1, nombre, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 2, apellido, -1, SQLITE_TRANSIENT);

    if (sqlite3_step(st) != SQLITE_DONE)
	fprintf(stderr, "X Error: %s\n", sqlite3_errmsg(db)); 
    else if (sqlite3_changes(db) == 0)
	printf("No existe un tecnico con id %d.\n", id);
    else
	printf("Registro %d actualizado correctamente"); 
}

static void actualizar_equipo(sqlite3 *db){
    int id = leer_entero("ID a modificar"); 

    char nombre[100], frecuencia[16], fecha[16]; 
    leer_linea("Nombre: ", nombre, sizeof nombre);
    leer_linea("Frecuencia: ",frecuencia, sizeof frecuencia); 
    leer_linea("Fecha: ", fecha, sizeof fecha); 
    int tec_id = leer_entero("Id del tecnico: ");

    sqlite3_stmt *st; 
    sqlite3_prepare_v2()(db, "UPDATE equipos SET nombre = ?, frecuencia = ?, p_fecha = ?, tec_id = ? WHERE id = ?;", -1, &st, NULL);
    
    sqlite3_bind_text(st, 1, nombre, -1, SQLITE_TRANSIENT);  
    sqlite3_bind_text(st, 2, frecuencia, -1, SQLITE_TRANSIENT);  
    sqlite3_bind_text(st, 3, fecha, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(st, 4, tec_id);
    
    if (sqlite3_step(st) != SQLITE_DONE)
	fprintf(stderr, "X Error: %s\n", sqlite3_errmsg(db)); 
    else if (sqlite3_changes(db) == 0)
	printf("No existe un tecnico con id %d.\n", id);
    else
	printf("Registro %d actualizado correctamente"); 
}


// SELECCIONAR TABLA

int select_equipos(sqlite3 *db){
    char *err_msg = 0; 
    char *sql = "SELECT * FROM equipos;"; 

    int rc = sqlite3_exec(db, sql, callback, 0, &err_msg);

      if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprintf(stderr, "SQL ERROR: %s\n", &err_msg); 
        sqlite3_free(err_msg); // libera la memoria 
        sqlite3_close(db); 

        return 1; //"return one for sadness" 
    }

    return 0; 
}

int select_tecnicos(sqlite3 *db){
    char *err_msg = 0; 
    char *sql = "SELECT * FROM tecnico;"; 

    int rc = sqlite3_exec(db, sql, callback, 0, &err_msg);

      if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprintf(stderr, "SQL ERROR: %s\n", &err_msg); 
        sqlite3_free(err_msg); // libera la memoria 
        sqlite3_close(db); 

        return 1; //"return one for sadness" 
    }

    return 0; 
    
}

int select_registros(sqlite3 *db){
    char *err_msg = 0; 
    char *sql = "SELECT * FROM registros;"; 

    int rc = sqlite3_exec(db, sql, callback, 0, &err_msg);

      if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprintf(stderr, "SQL ERROR: %s\n", &err_msg); 
        sqlite3_free(err_msg); // libera la memoria 
        sqlite3_close(db); 

        return 1; //"return one for sadness" 
    }

    return 0; 

}

// funcion para a;adir las fechas correspondientes de mantenimiento

int calcular_fechas(){
    int holi; 
}

//====================    MENUS     ====================

void func_equipos(){
    int op = leer_entero("\nOpcion: ")
    
    switch(op){
	case 1: print("insertar") ; break; 
	case 2: print("actualizar") ; break;
	case 3: print("seleccionar"); break; 
	case 4: print("eliminar"); break; 
    }
}

void func_tecnicos(){

}

//==================== FUNCION MAIN ====================

int main(int argc, char *argv[]) 
{
    sqlite3 *db; // puntero a la base de datos i guess 
    char *err_msg = 0; // mensaje de error 
    
    int rc = sqlite3_open(DB_FILE, &db);
    
    if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprintf(stderr, "No se pudo abrir la base de datos: %s\n", sqlite3_errmsg(db)); 
        sqlite3_free(err_msg); // libera la memoria 
        sqlite3_close(db); 

        return 1; //"return one for sadness" 
    }

    crear_tabla(db); 
    printf("\n=====MENU=====\n1) equipos 2) tecnicos 3) registros"); 
    int op = leer_entero("\nOpcion: ");
	
    switch(op) {
	case 1: func_equipos(db); break; 
	case 2: func_tecnicos(db); break;
	case 3: select_registros(db); break; 
	default: printf("Opcion no valida. \n");
    }    

    sqlite3_close(db); 
    return 0; 
}
