#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>


//funzione per la ricezione di un messaggio
void recv_msg(int sd, char *msg) {
    int ret;
    int len;
    uint16_t nlen;

    //ricevo la lunghezza del messaggio
    ret = recv(sd, (void*)&nlen, sizeof(uint16_t), 0);
    if(ret == -1) {
        perror("Errore in ricezione della lunghezza del messaggio");
        exit(1);
    }

    //converto la lunghezza del messaggio in formato host
    len = ntohs(nlen);

    //ricevo il messaggio
    ret = recv(sd, (void*)msg, len, 0);
    if(ret == -1) {
        perror("Errore in ricezione del messaggio");
        exit(1);
    }
    if(ret == 0) {
        printf("Connessione chiusa dal server\n");
        exit(1);
    }
}

//funzione per l'invio di un messaggio
void send_msg(int sd, char *msg) {
    int ret;
    int len;
    uint16_t nlen;

    len = strlen(msg) + 1;
    //converto la lunghezza del messaggio in formato network
    nlen = htons(len);   

    //invio la lunghezza del messaggio
    ret = send(sd, (void*)&nlen, sizeof(uint16_t), 0);
    if(ret == -1) {
        perror("Errore in invio della lunghezza del messaggio");
        exit(1);
    }
    
    //invio il messaggio
    ret = send(sd, (void*)msg, len, 0);
    if(ret == -1) {
        perror("Errore in invio del messaggio");
        exit(1);
    }
    if(ret == 0) {
        printf("Connessione chiusa dal server\n");
        exit(1);
    }
}

void lista_comandi_client(){
    printf("Lista dei comandi:\n");
    printf("> start room: avvia il gioco nella stanza specificata da un numero intero\n");
    printf("> look [location | object]: fornisce una breve descrizione della stanza, delle sue locazioni e dei suoi oggetti\n");
    printf("> take object: raccogliere ed analizzare meglio l'oggetto presente nella stanza corrente\n");
    printf("> use object1 [object2]: usare l'oggetto 1 già raccolto, oppure usarlo su un oggetto 2 non ancora raccolto\n");
    printf("> objs: mostra l'elenco degli oggetti raccolti in quel momento\n");
    printf("> logout: disconnette l'utente che si era loggaato in precedenza\n");
    printf("> end: termina il gioco e la connessione col server\n");            
}

