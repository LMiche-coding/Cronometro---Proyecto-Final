#include "sqlite3.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
//#incluse <ncurses.h>
//#icclude <curses.h>

#DEFINE DB_FILE "crono.db"

// unas vainas que no entiendo 
static void leer_lineas(const char *msg, char *buf, size_t n){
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

static void insert_datos(sqlite3 *db){
    char *err_msg = 0; 
    char nombre[100], frecuencia[16], fecha[16]; 
    leer_linea("Nombre: ", nombre, sizeof nombre);
    leer_linea("Frecuencia: ",frecuencia, sizeof frecuencia); 
    leer_linea("Fecha: ", fecha, sizeof fecha); 
    
    sqlite3_stmt *st; 
    const char *sql = "INSERT INTO equipos (nombre, frecuencia, p_fecha) VALUES (?,?,?)"
         
    int rc = sqllite3_exec(db, sql, callback, 0, &err_msg);

      if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprintf(stderr, "SQL ERROR: %s\n", &err_msg); 
        sqlite3_free(err_msg); // libera la memoria 
        sqlite3_close(db); 

        return ; //"return nothing for sadness" 
    }

    sqlite3_bind_text(st, 1, nombre, -1, SQLITE_TRANSIENT);  
    sqlite3_bind_text(st, 1, frecuencia, -1, SQLITE_TRANSIENT);  
    sqlite3_bind_text(st, 1, p_fecha, -1, SQLITE_TRANSIENT);

    if (sqlite3_step(st) == SQLITE_DONE)
	printf("Insertado con id = %lld\n", (long long)sqlite3_last_insert_rowid(db));
    else
	fprintf(stderr, "ERROR: %s\n", sqlite3_errmsg(db));

    sqlite3_finalize(st); 

} 

int selectTable(sqlite3 *db){
    char *err_msg = 0; 
    char *sql = "SELECT * FROM equipos;"; 

    int rc = sqllite3_exec(db, sql, callback, 0, &err_msg);

      if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprintf(stderr, "SQL ERROR: %s\n", &err_msg); 
        sqlite3_free(err_msg); // libera la memoria 
        sqlite3_close(db); 

        return 1; //"return one for sadness" 
    }
    
    return 0; 
}


//===== creando la tabla de la base de datos =====// 
static int crear_tabla(sqlite3 *db){
    const char *sql = "CREATE TABLE IF NOT EXISTS equipos (ID INTENGER PRIMARY KEY AUTOINCREMENT, nombre TEXT, frecuencia TEXT NOT NULL, p_fecha TEXT NOT NULL);";

    rc = sqlite3_exec(db, sql, 0, 0, &err_msg);
    
     if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprintf(stderr, "ERROR SQL: %s\n", err_msg); 
        sqlite3_free(err_msg); 
        sqlite3_close(db);  

        return 1; //"return one for sadness" 
    }
}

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

    if (argc > 1 && strcmp(argv[1], "-s") == 0) {
        selectTable(db); 
    }

    
    printf("\n=====MENU=====\n
	    1) crear"); 
    int op = leer_entero("Opcion: ")
    switch (op) {
	case 1: insert_datos(db);
	default: printf("Opcion no valida. \n")
    }    

    sqlite3_close(db); 
    return 0; 
}
