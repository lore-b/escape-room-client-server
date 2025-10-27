#include "utility.h"

#define DIM_BUFFER 1024

bool client_on = 0;
bool loggato = 0;
bool started = 0;
bool inroom = 0;
bool informazioni = 1;      //lo metto a 0 solo quando chiamo ricorsivamente gestione_risposta()
int sd;                        
               
void autenticazione();
void start_game();
void gestione_risposta(char* risp);
void chiedi_info();


int main(int argc, char *argv[]) {
    int ret;                        
    struct sockaddr_in sv_addr;         
    uint16_t porta;                      
    char msg[DIM_BUFFER];
    char risposta[DIM_BUFFER];

    // Verifica che ci sia un argomento per la porta
    if (argc != 2) {
        printf("Inserire correttamente la porta.\n\n\tSintassi: ./client <porta>\n\n");
        exit(1);
    }
    porta = htons(4242);

    client_on = 1;

    //creazione e connessione del socket di comunicazione con il server e inizializzazione dell'indirizzo del server
    sd = socket(AF_INET, SOCK_STREAM, 0);
    if(sd < 0){
        perror("Errore in fase di creazione del socket: \n");
        exit(1);
    }

    memset(&sv_addr, 0, sizeof(sv_addr));
	sv_addr.sin_family=AF_INET;
	sv_addr.sin_port=porta;
	inet_pton(AF_INET, "127.0.0.1", &sv_addr.sin_addr);

    ret = connect(sd, (struct sockaddr*)&sv_addr, sizeof(sv_addr));
    if(ret == -1){
        perror("Errore in fase di connesione: \n");
        exit(1);
    }
    printf("Connessione al server riuscita sulla porta: %d\n", ntohs(sv_addr.sin_port));
    

    while(client_on){
    //sign up o login dell'utente se non si è già autenticato
        while(!loggato){
            printf("***************************** BENVENUTO ****************************************\n");
            printf("> login \t --> per accedere al proprio account\n");
            printf("> signup\t --> per creare un nuovo account\n");
            printf("********************************************************************************\n");
            autenticazione();
        }

        //giocatori loggati, ora posso fare la logout oppure entrare nelle stanze per iniziare il gioco
        do{
            printf("****************************** GIOCO INIZIATO **********************************\n");
            lista_comandi_client();
            printf("\nLista delle stanze:\n");
            printf("1. Lo studio del professore\n");
            printf("2. La stanza del segretario\n");
            printf("********************************************************************************\n\n");
            start_game();
        }while(!inroom && loggato); 

        //attendi che l'altro giocatore entri nella stanza     
        while(!started && loggato){
            printf("Attendi la connessione dell'altro giocatore\n");
            recv_msg(sd, risposta);
            gestione_risposta(risposta);
        }

        //ciclo di gioco
        while(started){
            strcpy(msg, "");
            printf("Inserisci il comando: ");
            memset(msg, 0, DIM_BUFFER);
            fgets(msg, DIM_BUFFER, stdin);
            send_msg(sd, msg);
            recv_msg(sd, risposta);
            gestione_risposta(risposta);
        }
    }
    return 0;
}

//funzione per la sign up o il login dell'utente
void autenticazione(){
    char cmd[10];
    char username[40];
    char password[20];
    char risposta[DIM_BUFFER];
    strcpy(username,"\0");
    strcpy(password,"\0");

        //ricevo il comando
        printf("Inserisci il comando: ");
        fgets(cmd, 10, stdin);
        sscanf(cmd, "%s", cmd);

        //controllo il comando dato da tastiera
        if(strcmp(cmd, "login") == 0 || strcmp(cmd, "signup") == 0){
            //richiedi username e password
            printf("Inserisci username: ");
            fgets(username, 20, stdin);
            printf("Inserisci password: ");
            fgets(password, 20, stdin);
            //controllo che sia stato inserito un username valido
            if(strlen(username) == 1){
                printf("Username non valido\n");
                return;
            }
            //invio il comando
            send_msg(sd, cmd);
            //invio username e password
            strcat(username, " ");
            strcat(username, password);
            send_msg(sd, username);
            memset(username, 0, 40);

        } else {
            strcpy(cmd, "");
            printf("Comando non valido\n");
            return;
        }

        recv_msg(sd, risposta);
        gestione_risposta(risposta);       
        

}

//funzione per iniziare il gioco o per fare logout
void start_game(){
    char cmd[10];
    char buf[DIM_BUFFER];
    char risposta[DIM_BUFFER];
    char n;                             //numero della stanza

    //ricevo il comando
    printf("Inserisci il comando: ");
    memset(buf, 0, DIM_BUFFER);
    fgets(buf, DIM_BUFFER, stdin);
    sscanf(buf, "%s %c", cmd, &n); 
    //controllo il comando
    if(strcmp(cmd, "start") == 0){
        //invio il comando
        send_msg(sd, cmd);
        //invio il numero della stanza
        send_msg(sd, &n);              
    } 
    else if(strcmp(cmd, "logout") == 0){                
        printf("Logout effettuato con successo\n");
        loggato = 0;
        return;
    } else {
        printf("Comando non valido per iniziare una partita o per fare logout\n");
        return;
    }
    
    recv_msg(sd, risposta);
    gestione_risposta(risposta);
}


//funzione per la gestione della risposta del server
void gestione_risposta(char* risp){
    int ret;
    char risposta[DIM_BUFFER];
    char enigma[DIM_BUFFER];
    memset(risposta, 0, DIM_BUFFER);

    if(strcmp(risp, "ALREG") == 0){         //already registered
        printf("L'utente è gia registrato\n");
    }
    if(strcmp(risp, "EXREG") == 0){         //registrazione eseguita
        loggato = 1;
        printf("Registrazione avvenuta con successo\n\n");
    }
    if(strcmp(risp, "NOLOG") == 0){         //no login
        printf("L'utente inserito è inesistente\n\n");
    }
    if(strcmp(risp, "PWERR") == 0){         //password errata
        printf("La password inserita è errata\n\n");
    }
    if(strcmp(risp, "EXLOG") == 0){         //login eseguito
        loggato = 1;
        printf("Login avvenuto con successo\n\n");
    }
    if(strcmp(risp, "PROOM") == 0){         //player in room
        inroom = true;
        printf("Il giocatore è entrato nella stanza con successo, attendi la connessione anche dell'altro giocatore\n\n");
    }
    if(strcmp(risp, "NROOM") == 0){         //room not exist
        printf("La stanza non esiste o è già stata selezionata\n\n");
    }
    if(strcmp(risp, "START") == 0){         //start game
        started = 1;
        inroom = 1;
        printf("Sei entrato nella stanza, l'altro giocatore ti stava aspettando, inizia la partita!\n\n");
    }
    if(strcmp(risp, "STARM") == 0){         //start modified
        started = 1;
        printf("L'altro giocatore è entrato nella stanza, inizia la partita!\n");

    }
    if(strcmp(risp, "ENDNW") == 0){         //end not win
        client_on = 0;
        loggato = 0;
        started = 0;
        ret=close(sd);
        if(ret==-1){
            perror("Errore in chiusura del socket\n\n");
            exit(1);
        }
        printf("La partita è terminata\n\n");
        return;
    }
    if(strcmp(risp, "NCOMD") == 0){         //comando non valido
        printf("Comando non valido\n\n");
        if(loggato)
            lista_comandi_client();
            printf("\n");
    }
    if(strcmp(risp, "NOLGT") == 0){         //logout non effettuato
        printf("Logout non effettuato, stai giocando una partita\n");
    }
    if(strcmp(risp, "EXLGT") == 0){         //logout effettuato
        loggato = 0;
        printf("Logout effettuato con successo\n");
    }
    if(strcmp(risp, "DESCR") == 0){         //description
        memset(risposta, 0, 1024);
        recv_msg(sd, risposta);
        printf("%s\n", risposta);
    }
    if(strcmp(risp, "WRLOK") == 0){         //wrong look (errore in scrittura dell'oggetto /location)
        printf("Errore in scrittura dell'oggetto/location\n");
    }
    if(strcmp(risp, "WRTAK") == 0){         //wrong take (oggetto non presente nella stanza)
        printf("L'oggetto non è presente nella stanza\n");
    }
    if(strcmp(risp, "TKNOO") == 0){         //take no object (utilizzato anche per la use)
        printf("Non è stato specificato nessun oggetto\n");
    }
    if(strcmp(risp, "JINBK") == 0){         //just in backpack
        printf("L'oggetto è già nello zaino\n");
    }
    if(strcmp(risp, "ENIGM") == 0){        
        memset(enigma, 0, 1024);
        recv_msg(sd, enigma);               
        printf("%s", enigma);
        memset(enigma, 0, 1024);
        recv_msg(sd, enigma);              
        printf("%s", enigma);
        memset(risposta, 0, 1024);
        fgets(risposta, 1024, stdin);
        send_msg(sd, risposta);             
        memset(risposta, 0, 1024);
        recv_msg(sd, risposta);             
        gestione_risposta(risposta);
        informazioni = 0;                   //serve a non chiedere le informazioni 2 volte di fila
    }
    if(strcmp(risp, "RISOK") == 0){         //risposta corretta
        printf("Oggetto sbloccato!\n");
    }
    if(strcmp(risp, "RISNO") == 0){         //risposta sbagliata
        printf("Risposta sbagliata, riprova\n");
    }
    if(strcmp(risp, "FULLB") == 0){         //zaino pieno
        printf("Lo zaino è pieno, non puoi più raccogliere oggetti!\n");
    }
    if(strcmp(risp, "OBJET") == 0){         //elenco oggetti nello zaino
        printf("Gli oggetti che ho nello zaino sono:\n");
        recv_msg(sd, risposta);
        printf("%s\n", risposta);
    }
    if(strcmp(risp, "NOOBK") == 0){         //non ci sono oggetti nello zaino
        printf("Non ci sono oggetti nello zaino!\n");
    }
    if(strcmp(risp, "NOOBJ") == 0){         //l'oggetto da utilizzare non è nello zaino
        printf("L'oggetto che stai cercando di utilizzare non è nello zaino.\n");

    }
    if(strcmp(risp, "NOUSE") == 0){         //oggetto non utilizzabile
        printf("L'oggetto non ha un uso.\n");
    }
    if(strcmp(risp, "ENDYW") == 0){         //end yes win
        client_on = 0;
        loggato = 0;
        started = 0;
        ret=close(sd);
        if(ret==-1){
            perror("Errore in chiusura del socket\n\n");
            exit(1);
        }
        printf("Congratulazioni! Hai vinto!\n");
        return;
    }
    if(strcmp(risp, "TIMEE") == 0){         //time expired
        started = 0;
        printf("Il tempo di gioco è scaduto. Avete perso.\n");
    }
    if(strcmp(risp, "USEPC") == 0){         //use pc
        printf("Digita il messaggio da inviare all'altro giocatore: ");
        memset(risposta, 0, DIM_BUFFER);
        fgets(risposta, DIM_BUFFER, stdin);
        send_msg(sd, risposta);             
    }
    if(strcmp(risp, "MSGCL") == 0){         //message client
        printf("ATTENZIONE!!! L'esecuzione del comando è stata interrotta perchè è arrivato un messaggio sul laptop che dice:\n");
        memset(risposta, 0, DIM_BUFFER);
        recv_msg(sd, risposta);
        printf("%s\n", risposta);
        printf("\nLa connessione è stata interrotta, non puoi ricevere altri messaggi...\n");
    }
    
    //aspetto di ricevere le informazioni sulla partita dal servrer
    if(informazioni && started){        
       chiedi_info(); 
    } else if(!informazioni){
        informazioni = 1;
    }

}

void chiedi_info(){
    char buf[1024];
    recv_msg(sd, buf);
    printf("\nInformazioni sulla partita:");
    printf("%s\n", buf);
    return;
}

