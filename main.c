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

static const char *txt(sqlite3_stmt *st, int i){
    const unsigned char *s = sqlite3_column_text(st, i); 
    return s ?  (const char *)s : "";  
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
    "tec_id	INTEGER,"
    "FOREIGN KEY (tec_id) REFERENCES tecnico(id)"
    ");"

    "CREATE TABLE IF NOT EXISTS historial ("
    "id 	INTEGER,"
    "nombre_equipo 	TEXT," 
    "frecuencia TEXT,"
    "p_fecha 	TEXT,"
    "tec_id	INTEGER,"
    "nombre_tec 	TEXT," 
    "apellido_tec 	TEXT,"
    "accion 	TEXT,"
    "fecha_cambio TEXT DEFAULT CURRENT_TIMESTAMP"
    ");"

    "CREATE TRIGGER IF NOT EXISTS trg_equipos_ins AFTER INSERT ON equipos BEGIN "
        "  INSERT INTO historial(id,nombre_equipo,frecuencia,p_fecha,tec_id,nombre_tec,apellido_tec,accion) "
        "  VALUES(NEW.id,NEW.nombre,NEW.frecuencia,NEW.p_fecha,NEW.tec_id,"
        "    (SELECT nombre FROM tecnico WHERE id=NEW.tec_id),"
        "    (SELECT apellido FROM tecnico WHERE id=NEW.tec_id),'INSERT'); "
        "END;"

        "CREATE TRIGGER IF NOT EXISTS trg_equipos_upd AFTER UPDATE ON equipos BEGIN "
        "  INSERT INTO historial(id,nombre_equipo,frecuencia,p_fecha,tec_id,nombre_tec,apellido_tec,accion) "
        "  VALUES(NEW.id,NEW.nombre,NEW.frecuencia,NEW.p_fecha,NEW.tec_id,"
        "    (SELECT nombre FROM tecnico WHERE id=NEW.tec_id),"
        "    (SELECT apellido FROM tecnico WHERE id=NEW.tec_id),'UPDATE'); "
        "END;"

        "CREATE TRIGGER IF NOT EXISTS trg_equipos_del AFTER DELETE ON equipos BEGIN "
        "  INSERT INTO historial(id,nombre_equipo,frecuencia,p_fecha,tec_id,nombre_tec,apellido_tec,accion) "
        "  VALUES(OLD.id,OLD.nombre,OLD.frecuencia,OLD.p_fecha,OLD.tec_id,"
        "    (SELECT nombre FROM tecnico WHERE id=OLD.tec_id),"
        "    (SELECT apellido FROM tecnico WHERE id=OLD.tec_id),'DELETE'); "
        "END;"
    ;     

    char *err_msg = 0; 

     int rc = sqlite3_exec(db, sql, 0, 0, &err_msg);
    
     if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como error
    {
        fprintf(stderr, "ERROR SQL: %s\n", err_msg); 
        sqlite3_free(err_msg); 
        sqlite3_close(db);  

        return 1; //"return one for sadness" 
    }

    return 0; 
}

// ejecutar 

static int ejecutar_id(sqlite3 *db, const char *sql, int id){
    sqlite3_stmt *st; 
    if (sqlite3_prepare_v2(db,sql,-1,&st, NULL) != SQLITE_OK){
	fprintf(stderr, "prepare: %s\n", sqlite3_errmsg(db));
	return -1; // for sadness
    }
	
    sqlite3_bind_int(st, 1, id); 
    int rc = sqlite3_step(st); 
    int cambios = sqlite3_changes(db); 
    sqlite3_finalize(st);
    
    if (rc != SQLITE_DONE){
	fprintf(stderr, "step: %s\n", sqlite3_errmsg(db)); 
	return -1; 
    }
    return cambios; 
}	


// INSERTAR DATOS EN LAS TABLAS TECNICO y EQUIPOS

static void insert_datos(sqlite3 *db){
    char nombre[100], fecha[16]; 
    leer_linea("Nombre: ", nombre, sizeof nombre);
    int frecuencia = leer_entero("cada cuantos dias?: "); 
    leer_linea("Fecha: ", fecha, sizeof fecha); 
    int tec_id = leer_entero("Id del tecnico: ");     


    if (frecuencia <= 0){
	fprintf(stderr, "La frecuencia debe ser mayor que 0.\n");
	return; 
    }

    sqlite3_stmt *st; 
    const char *sql = "INSERT INTO equipos (nombre, frecuencia, fecha, p_fecha, tec_id)" 
    "SELECT ?1, ?2, date(?3), date(?3, '+' || ?2 || ' days'), ?4"
    "WHERE date(?3) IS NOT NULL;";
         
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK){
	fprintf(stderr, "prepare: %s\n", sqlite3_errmsg(db)); 
	return; 
    }

    sqlite3_bind_text(st, 1, nombre, -1, SQLITE_TRANSIENT);  
    sqlite3_bind_int(st, 2, frecuencia);  
    sqlite3_bind_text(st, 3, fecha, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(st,4, tec_id);

    if (sqlite3_step(st) != SQLITE_DONE)
	fprintf(stderr, "ERROR: %s\n", sqlite3_errmsg(db));
    else if (sqlite3_changes(db) == 0)
	fprintf(stderr, "FORMATO INCORRECTO. USA AAAA-MM-DD");
    else
	printf("Insertado con id = %lld\n", (long long)sqlite3_last_insert_rowid(db)); 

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

void select_equipos(sqlite3 *db){
    sqlite3_stmt *st;
    const char *sql =
        "SELECT e.id, e.nombre, e.frecuencia, e.fecha, e.p_fecha, "
        "       t.id, t.nombre, t.apellido "
        "FROM equipos e "
        "INNER JOIN tecnico t ON t.id = e.tec_id";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) {
        fprintf(stderr, "prepare: %s\n", sqlite3_errmsg(db));
        return;
    }

    printf("\n%-4s %-20s %-12s %-12s %-14s %-11s %-15s %-15s\n",
           "ID", "NOMBRE", "FRECUENCIA", "FECHA", "PROXIMA FECHA",
           "ID TECNICO", "NOMBRE TEC", "APELLIDO TEC");
    printf("----------------------------------------------------------------"
           "-----------------------------------------\n");

    int filas = 0;
    while (sqlite3_step(st) == SQLITE_ROW) {
        printf("%-4d %-20s %-12s %-12s %-14s %-11d %-15s %-15s\n",
               sqlite3_column_int(st, 0),
               txt(st, 1),
               txt(st, 2),
               txt(st, 3),
               txt(st, 4),
               sqlite3_column_int(st, 5),
               txt(st, 6),
               txt(st, 7));
        filas++;
    }

    if (filas == 0) printf("(tabla vacia) \n"); 
    sqlite3_finalize(st); 
}

void select_tecnicos(sqlite3 *db) {
    sqlite3_stmt *st;
    const char *sql = "SELECT id, nombre, apellido FROM tecnico";
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) {
        fprintf(stderr, "prepare: %s\n", sqlite3_errmsg(db));
        return;
    }

    printf("\n%-4s %-20s %-20s\n", "ID", "NOMBRE", "APELLIDO");
    printf("--------------------------------------------\n");

    int filas = 0;
    while (sqlite3_step(st) == SQLITE_ROW) {
        printf("%-4d %-20s %-20s\n",
               sqlite3_column_int(st, 0),
               txt(st, 1),
               txt(st, 2));
        filas++;
    }
    if (filas == 0) printf("(tabla vacia)\n");
    sqlite3_finalize(st);
}

void select_registros(sqlite3 *db) {
    
    sqlite3_stmt *st; 
    
    const char *sql = "SELECT id, nombre_equipo, frecuencia, p_fecha,"
    "	tec_id, nombre_tec, apellido_tec FROM historial"; 

    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK){
	fprintf(stderr, "prepare: %s\n", sqlite3_errmsg(db));
	return; 
    }

    printf("\n%-4s %-20s %-12s %-14s %-8s %-15s %-15s\n",
	    "ID", "EQUIPO", "FRECUENCIA", "PROXIMA FECHA",
	    "ID TEC", "NOMBRE TEC", "APELLIDO TEC"); 
    printf("------------------------------------------------------------"  "----------------------------------\n" );

    int filas = 0; 

    while (sqlite3_step(st) == SQLITE_ROW){
	printf("%-4d %-20s %-12s %-14s %-8d %-15s %-15s\n",
               sqlite3_column_int(st, 0),
               txt(st, 1),
               txt(st, 2),
               txt(st, 3),
               sqlite3_column_int(st, 4),
               txt(st, 5),
               txt(st, 6));
        filas++; 
    }

    if (filas == 0) printf("(historial vacio)\n");
    sqlite3_finalize(st); 

}

void select_proximos(sqlite3 *db){
    sqlite3_stmt *st; 
    const char *sql = 
	"SELECT e.id, e.nombre, e.p_fecha,"
	"    CAST(julianday(e.p_fecha) - julianday(date('now','localtime')) AS INTEGER),"
    "	t.nombre, t.apellido"
    " FROM equipos e LEFT JOIN tecnico t on t.id = e.tec_id"
    " ORDER BY e.p_fecha ASC LIMIT?;";

    if(sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK){
	fprintf(stderr, "prepare: %s\n", sqlite3_errmsg(db)); 
	return; 
    }

    sqlite3_bind_int(st,1,10); 
    
    printf("\n%-4s %-20s %-12s %-6s %-15s %-15s\n",
           "ID", "EQUIPO", "PROX. FECHA", "DIAS", "TECNICO", "APELLIDO");
    printf("--------------------------------------------------------------------------\n");

    int filas = 0;
    while (sqlite3_step(st) == SQLITE_ROW) {
        int dias = sqlite3_column_int(st, 3);
        printf("%-4d %-20s %-12s %-6d %-15s %-15s%s\n",
               sqlite3_column_int(st, 0), txt(st, 1), txt(st, 2), dias,
               txt(st, 4), txt(st, 5), dias < 0 ? "  VENCIDO" : "");
        filas++;
    }
    if (filas == 0)printf("sin equipos\n");
    sqlite3_finalize(st);

}


// ELIMINAR TABLAS

static void eliminar_equipos(sqlite3 *db){
    int id = leer_entero("ID a eliminar: "); 
    sqlite3_stmt *st; 
    if (sqlite3_prepare_v2(db, "DELETE FROM equipos WHERE id = ?", -1, &st, NULL) != SQLITE_OK){
	fprintf(stderr, "ERROR: %s\n", sqlite3_errmsg(db));
	return; 
    };

    sqlite3_bind_int(st,1,id); 
    
    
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

    if (sqlite3_exec(db, "BEGIN;", NULL, NULL, NULL) != SQLITE_OK){
	fprintf(stderr, "X Error: %s\n", sqlite3_errmsg(db));
	return; 
    }

    // para guardar en el historial antes de eliminar al tecnico

    if (ejecutar_id(db,
            "INSERT INTO historial(id, nombre_equipo, frecuencia, p_fecha, "
            "tec_id, nombre_tec, apellido_tec) "
            "SELECT e.id, e.nombre, e.frecuencia, e.p_fecha, "
            "       t.id, t.nombre, t.apellido "
            "FROM equipos e JOIN tecnico t ON t.id = e.tec_id "
            "WHERE t.id = ?;", id) < 0) goto fallo;

    // actualizar la tabla equipos para que no interfiera cuando se borre el tecnico 

    if (ejecutar_id(db, "UPDATE equipos SET tec_id = NULL WHERE tec_id = ?;", id) < 0) goto fallo; 

    // borrar el tecnico

    int borrados = ejecutar_id(db, "DELETE FROM tecnico WHERE id = ?;", id); 
    if (borrados < 0) goto fallo; 
    if (borrados == 0){
	printf("No existe un tecnico con id %d. \n", id); 
	goto fallo; 
    }

    if (sqlite3_exec(db, "COMMIT;", NULL, NULL, NULL) != SQLITE_OK){
	fprintf(stderr, "X ERROR: %s\n", sqlite3_errmsg(db));
	goto fallo;
    }

    printf("Tecnico %d eliminado; sus equipos quedaron sin tecnico. \n",id);
    return; 

    fallo: 
	sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL); 
}

//====================    MENUS     ====================

int func_equipos(sqlite3 *db){
   
    int op = -1; 
    do {
    printf("\n=====MENU=====\n" 
	"1) insertar 2) actualizar 3) registros\n"
	"4) eliminar 0) salir \n");

     op = leer_entero("\nOpcion: ");
	switch(op){
	    case 1: printf("\ninsertar\n");  insert_datos(db); break; 
	    case 2: printf("\nactualizar\n"); actualizar_equipo(db) ; break;
	    case 3: printf("\nREGISTROS\n"); select_equipos(db); break; 
	    case 4: printf("\neliminar\n"); eliminar_equipos(db); break; 
	    case 0: printf("\nSALIR...\n"); return 0; break;
	    default: printf("Opcion no valida. \n"); break; 
	}} while (op != 0);  

    return 0; 
}

int func_tecnicos(sqlite3 *db){
    int op = -1; 
    do {
    printf("\n=====MENU=====\n" 
	"1) insertar 2) actualizar 3) registros\n"
	"4) eliminar 0) salir \n");

    op = leer_entero("\nOpcion: "); 
	switch(op){
	    case 1: printf("insertar");  insert_tec(db); break; 
	    case 2: printf("actualizar"); actualizar_tec(db) ; break;
	    case 3: printf("seleccionar"); select_tecnicos(db); break; 
	    case 4: printf("eliminar"); eliminar_tecnico(db); break; 
	    case 0: printf("\nSALIR...\n"); return 0; break;
	    default: printf("Opcion no valida. \n"); break; 
	}
    } while (op != 0); 

    return 0; 
}

//==================== FUNCION MAIN ====================

int main() 
{
    sqlite3 *db; // puntero a la base de datos i guess 
    char *err_msg = 0; // mensaje de error 
    int op = -1; 
    int rc = sqlite3_open(DB_FILE, &db);
    
    if (rc != SQLITE_OK) // pues si no abre la base de datos manda esto como errornsertar
    {
        fprintf(stderr, "No se pudo abrir la base de datos: %s\n", sqlite3_errmsg(db)); 
        sqlite3_free(err_msg); // libera la memoria 
        sqlite3_close(db); 

        return 1; //"return one for sadness" 
    }

    
    crear_tabla(db);
	
    do { 
    printf("\n=====MENU=====\n1) equipos 2) tecnicos 3) registros\n4) proximos 0) salir"); 
    op = leer_entero("\nOpcion: ");
	switch(op) {
	    case 1: func_equipos(db); break; 
	    case 2: func_tecnicos(db); break;
	    case 3: select_registros(db); break; 
	    case 4: select_proximos(db); break;
	    case 0: return 0; break; 
	    default: printf("Opcion no valida. \n"); break; 
	}
    }  while (op != 0);   

    sqlite3_close(db); 
    return 0; 
}
