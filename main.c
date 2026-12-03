#include "sqlite3.h"
#include <stdio.h>

int main() 
{
    sqlite3 *db; // puntero a la base de datos i guess 
    char *err_msg = 0; // mensaje de error 
    
    int rc = sqlite3_open("crono.db", &db);
    
    if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprint(stderr, "No se pudo abrir la base de datos: %s\n", sqlite3_errmsg(db)); 
        sqlite3_free(err_msg); // libera la memoria 
        sqlite3_close(db); 

        return 1; //"return one for sadness" 
    }

    char *sql = "CREATE TABLE equipos(ID INTENGER PRIMARY KEY, Nombre TEXT, frecuencia TEXT NOT NULL, p_fecha_mantenimiento TEXT NOT NULL);"

    rc = sqlite3_exec(db, sql, 0, 0, &err_msg);
    
     if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprint(stderr, "ERROR SQL: %s\n", err_msg); 
        sqlite3_free(err_msg); 
        sqlite3_close(db);  
    }




}