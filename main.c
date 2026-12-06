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
#include <ncurses.h>
#include <curses.h>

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
    "fecha 	TEXT NOT NULL,"
    "p_fecha	TEXT NOT NULL,"
    "tec_id	INTEGER NOT NULL,"
    "FOREIGN KEY (tec_id) REFERENCES tecnico(id)"
    ");"

    "CREATE TABLE IF NOT EXISTS historial ("
    "id 	INTEGER,"
    "nombre 	TEXT," 
    "frecuencia TEXT,"
    "p_fecha 	TEXT,"
    "tec_id	INTEGER,"
    "nombre 	TEXT," 
    "apellido 	TEXT"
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
    leer_linea("cada cuantos dias?: ",frecuencia, sizeof frecuencia); 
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
    
    sqlite3_prepare_v2(db, "UPDATE tecnico SET nombre = ?, apellido = ? WHERE id = ?;", -1, &st, NULL);
    
    sqlite3_bind_text(st, 1, nombre, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(st, 2, apellido, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(st, 3, id); 

    if (sqlite3_step(st) != SQLITE_DONE)
	fprintf(stderr, "X Error: %s\n", sqlite3_errmsg(db)); 
    else if (sqlite3_changes(db) == 0)
	printf("No existe un tecnico con id %d.\n", id);
    else
	printf("Registro %d actualizado correctamente \n", id); 
    sqlite3_finalize(st); 
}

static void actualizar_equipo(sqlite3 *db){
    int id = leer_entero("ID a modificar"); 

    char nombre[100], frecuencia[16], fecha[16]; 
    leer_linea("Nombre: ", nombre, sizeof nombre);
    leer_linea("Frecuencia: ",frecuencia, sizeof frecuencia); 
    leer_linea("Fecha: ", fecha, sizeof fecha); 
    int tec_id = leer_entero("Id del tecnico: ");

    sqlite3_stmt *st; 
    sqlite3_prepare_v2(db, "UPDATE equipos SET nombre = ?, frecuencia = ?, p_fecha = ?, tec_id = ? WHERE id = ?;", -1, &st, NULL);
    
    sqlite3_bind_text(st, 1, nombre, -1, SQLITE_TRANSIENT);  
    sqlite3_bind_text(st, 2, frecuencia, -1, SQLITE_TRANSIENT);  
    sqlite3_bind_text(st, 3, fecha, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(st, 4, tec_id);
    sqlite3_bind_int(st, 5, id); 

    if (sqlite3_step(st) != SQLITE_DONE)
	fprintf(stderr, "X Error: %s\n", sqlite3_errmsg(db)); 
    else if (sqlite3_changes(db) == 0)
	printf("No existe un tecnico con id %d.\n", id);
    else
	printf("Registro %d actualizado correctamente", id); 
    sqlite3_finalize(st); 
}


// SELECCIONAR TABLA

int select_equipos(sqlite3 *db){
    sqlite3_stmt *st; 
    const char *sql = "SELECT * from equipos INNER JOIN tecnico ON tecnico.id = equipos.tec_id";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK){
	fprintf(stderr, "prepare: %s\n", sqlite3_errmsg(db)); 
	return;         
    }

    printf("\n%-4s %-5 %-5 %-5 %-5 %-5 %-5 %-5", "ID", "NOMBRE", "FRECUENCIA", "FECHA", "PROXIMA FECHA", "ID TECNICO", "NOMBRE TEC", "APELLIDO TEC");
    printf("=================================================================\n");
    int filas = 0; 
    while (sqlite3_step(st) == SQLITE_ROW){
	const unsigned char *correo = sqlite3_column_text(st, 3); 
	printf("%-4s %-5 %-5 %-5 %-5 %-5 %-5 %-5\n", 
	    sqlite3_column_int (st, 0),
	    (const char *)sqlite3_column_text(st,1),
	    sqlite3_column_int(st,2));
	filas++; 
	    
    }
}

int select_tecnicos(sqlite3 *db){
    sqlite3_stmt *st; 
    const char *sql = "SELECT * from tecnico";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK){
	fprintf(stderr, "prepare: %s\n", sqlite3_errmsg(db)); 
	return;         
    }

    printf("\n%-4s %-5 %-5", "ID", "NOMBRE", "APELLIDO");
    printf("=================================================================\n");
    int filas = 0; 
    while (sqlite3_step(st) == SQLITE_ROW){
	const unsigned char *correo = sqlite3_column_text(st, 3); 
	printf("%-4s %-5 %-5\n", 
	    sqlite3_column_int (st, 0),
	    (const char *)sqlite3_column_text(st,1),
	    sqlite3_column_int(st,2));
	filas++; 
	    
    }
}

int select_registros(sqlite3 *db){ 
    sqlite3_stmt *st; 
    const char *sql = "SELECT * from registros";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK){
	fprintf(stderr, "prepare: %s\n", sqlite3_errmsg(db)); 
	return;         
    }

    printf("\n%-4s %-5 %-5 %-5 %-5 %-5 %-5 %-5", "ID", "NOMBRE", "FRECUENCIA", "FECHA", "PROXIMA FECHA", "ID TECNICO", "NOMBRE TEC", "APELLIDO TEC");
    printf("=================================================================\n");
    int filas = 0; 
    while (sqlite3_step(st) == SQLITE_ROW){
	const unsigned char *correo = sqlite3_column_text(st, 3); 
	printf("%-4s %-5 %-5 %-5 %-5 %-5 %-5 %-5\n", 
	    sqlite3_column_int (st, 0),
	    (const char *)sqlite3_column_text(st,1),
	    sqlite3_column_int(st,2));
	filas++; 
	    
    }
}

// ELIMINAR TABLAS

static void eliminar_equipos(sqlite3 *db){
    int id = leer_entero("ID a eliminar: "); 
    sqlite3_stmt *st; 
    sqlite3_prepare_v2(db, "DELETE FROM equipos WHERE id = ?", -1, &st, NULL);
    
    if (sqlite3_step(st) != SQLITE_DONE)
	fprintf(stderr, "ERROR: %s\n", sqlite3_errmsg(db)); 
    else if (sqlite3_changes(db) == 0)
	printf("No existe un equipo con ese id %d.\n", id);
    else
	printf("REGISTRO %d ELIMINADO.\n", id);
    sqlite3_finalize(st); 
    

}

static void eliminar_tecnico(sqlite3 *db){
    int id = leer_entero("ID a eliminar: "); 
    sqlite3_stmt *st; 
    sqlite3_prepare_v2(db, "DELETE FROM tecnico WHERE id = ?", -1, &st, NULL);
    
    if (sqlite3_step(st) != SQLITE_DONE)
	fprintf(stderr, "ERROR: %s\n", sqlite3_errmsg(db)); 
    else if (sqlite3_changes(db) == 0)
	printf("No existe un equipo con ese id %d.\n", id);
    else
	printf("REGISTRO %d ELIMINADO.\n", id);
    sqlite3_finalize(st); 
} 

// funcion para a;adir las fechas correspondientes de mantenimiento

int calcular_fechas(){
    int holi; 
}

//====================    MENUS     ====================

int func_equipos(sqlite3 *db){
    printf("\n=====MENU=====\n1)" 
	"1) innsertar 2) actualizar 3) registros\n"
	"4) eliminar 0) salir \n");

    int op = leer_entero("\nOpcion: ");

    switch(op){
	case 1: printf("\ninsertar\n");  insert_datos(db); break; 
	case 2: printf("\nactualizar\n"); actualizar_equipo(db) ; break;
	case 3: printf("\nREGISTROS\n"); select_equipos(db); break; 
	case 4: printf("\neliminar\n"); break;
	case 0: printf("\nSALIR...\n"); return 0; break;
	default: printf("Opcion no valida. \n"); break; 
	
    }
}

int func_tecnicos(sqlite3 *db){ 
    printf("\n=====MENU=====\n1)" 
	"1) innsertar 2) actualizar 3) registros\n"
	"4) eliminar 0) salir \n");

    int op = leer_entero("\nOpcion: "); 
    switch(op){
	case 1: printf("insertar");  insert_tec(db); break; 
	case 2: printf("actualizar"); actualizar_tec(db) ; break;
	case 3: printf("seleccionar"); select_tecnicos(db); break; 
	case 4: printf("eliminar"); break;
	case 0: printf("\nSALIR...\n"); return 0; break;
	default: printf("Opcion no valida. \n"); break; 
    }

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
	default: printf("Opcion no valida. \n"); break; 
    }    

    sqlite3_close(db); 
    return 0; 
}
