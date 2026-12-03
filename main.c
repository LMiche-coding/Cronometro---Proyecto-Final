#include "sqlite3.h"
#include <stdio.h>
#include <string.h>

int callback(void *NotUsed, int argc, char **argv, char **azColName) {
    return 0; 
}

int insert_datos(sqlite3 *db){
    char *err_msg = 0; 
    char bitch; 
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

int main(int argc, char *argv[]) 
{
    sqlite3 *db; // puntero a la base de datos i guess 
    char *err_msg = 0; // mensaje de error 
    
    int rc = sqlite3_open("crono.db", &db);
    
    if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprintf(stderr, "No se pudo abrir la base de datos: %s\n", sqlite3_errmsg(db)); 
        sqlite3_free(err_msg); // libera la memoria 
        sqlite3_close(db); 

        return 1; //"return one for sadness" 
    }

    char *sql = "CREATE TABLE equipos IF NOT EXISTS (ID INTENGER PRIMARY KEY, Nombre TEXT, frecuencia TEXT NOT NULL, p_fecha_mantenimiento TEXT NOT NULL);";

    rc = sqlite3_exec(db, sql, 0, 0, &err_msg);
    
     if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprintf(stderr, "ERROR SQL: %s\n", err_msg); 
        sqlite3_free(err_msg); 
        sqlite3_close(db);  

        return 1; //"return one for sadness" 
    }

    if (argc > 1 && strcmp(argv[1], "-s") == 0) {
        selectTable(db); 
    }

    insert_datos(db); 

    sqlite3_close(db); 
    return 0; 
}