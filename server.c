#include "utility.h"

#define DIM_BUFFER 1024
#define TIME 600

//strutture di gioco
struct location{
    char nome[100];
    char descrizione[DIM_BUFFER];
};

struct oggetto{
    char nome[100];
    char descrizione[DIM_BUFFER];
    char desc_bloccato[DIM_BUFFER];      
    char indizio[DIM_BUFFER];
    bool preso;
    bool bloccato;
    int enigma;
};

struct enigma{
    char domanda[DIM_BUFFER];
    char risposta[DIM_BUFFER];
};

struct stanza{
    int client_sd;
    char descrizione[DIM_BUFFER];
    struct location locazioni[2];
    struct oggetto oggetti[5];
    struct enigma enigmi[2];
    int zaino[5];                   
    int n_loc;
    int n_obj;
    int obj_zaino;
    
};

struct partita{
    int token;
    int token_rimasti;
    int tempo;              
};


//dichiaro le variabili globali
int client_connessi;
time_t time_start;
char msg_client[DIM_BUFFER];
int fdmax;
fd_set master, read_fds;  

//variabili i controllo
bool server_on = false;
bool end_game = false;
bool started = false;
bool inizializzate = false;
bool win = false;
bool timee = false;
bool use_pc = false;
bool comunic = false;

//dichiaro le strutture statiche
struct stanza room[2];

//dichiaro il puntatore alla struttura partita che verrà inizializzata
struct partita partita;
struct partita* game = &partita;


//dichiarazioni delle funzioni
void toggleServer();
void gestione_client(int sd, char* buf);
void info(int sd);
void signup(int sd);
void login(int sd);
void start(int sd);
void end(int sd);
bool stanza_disponibile(int n);
void init_struct();
void logout(int sd);
void look(int sd, char* arg);
int search_room(int sd);
void take(int sd, char* obj);
int loc(int n, char* arg);
int object(int n, char* arg);
void objs(int sd);
void use(int sd, char* arg1);
bool search_obj(int n, char* obj);
void invio_start(int sd, int n_stanza);
void azzeramento();
void help_recive(int sd, char* buffer);
void help_send(int sd);

int main(int argc, char *argv[]) {
    int i;
    int listener, new_sd, ret;
    struct sockaddr_in sv_addr;         
    uint16_t porta = 4242;
    char buffer[1024];
    client_connessi = 0;

    int len;
    struct sockaddr_in client_addr;                   

    //creazione e bind del socket di ascolto
    listener = socket(AF_INET, SOCK_STREAM, 0);
    if(listener < 0){
        perror("Errore in fase di creazione del socket: \n");
        exit(1);
    }
    memset(&sv_addr, 0, sizeof(sv_addr));
    sv_addr.sin_family=AF_INET;
    sv_addr.sin_port=htons(porta);
    sv_addr.sin_addr.s_addr=INADDR_ANY;

    ret = bind(listener, (struct sockaddr*)&sv_addr, sizeof(sv_addr));
    if(ret == -1){
        perror("Errore in fase di bind: \n");
        exit(1);
    }

    //metto il socket in ascolto (max 2 connessioni in coda perchè è un gioco a 2 giocatori)
    ret = listen(listener, 2);
    if(ret == -1){
        perror("Errore in fase di listen: \n");
        exit(1);
    }

    //inizializzazione per select
    FD_ZERO(&master);
    FD_ZERO(&read_fds);
    FD_SET(0, &master);        
    FD_SET(listener, &master);
    fdmax = listener;

    //toggle server se questo è off
    while(!server_on){
        printf("***************************** SERVER STARTED *********************************\n");
        printf("Digita un comando:\n");
        printf("1) start --> avvia il server di gioco\n");
        printf("2) stop  --> termina il server\n");
        printf("******************************************************************************\n");
        toggleServer();
    }

    //ciclo in attesa di connessioni
    while(server_on){
        read_fds = master;
        ret = select(fdmax+1, &read_fds, NULL, NULL, NULL);
        if(ret == -1){
            perror("Errore in fase di select: \n");
            exit(1);
        }
        for(i=0; i<=fdmax; i++){
            if(FD_ISSET(i, &read_fds)){
                if(i == 0){
                    //gestione del comando stdin
                    toggleServer();
                } else
                if(i == listener){
                    //gestione del socket di ascolto
                    len = sizeof(client_addr);
                    new_sd = accept(listener, (struct sockaddr*)&client_addr, (socklen_t*)&len);
                    if(new_sd == -1){
                        perror("Errore in fase di accept: \n");
                        exit(1);
                    }
                    printf("Connessione accettata sulla porta %d\n", ntohs(porta));

                    FD_SET(new_sd, &master);
                    if(new_sd > fdmax){
                        fdmax = new_sd;
                    }
                } else {
                    //gestione del socket di comunicazione con il client
                    recv_msg(i, buffer);
                    gestione_client(i, buffer);
                }
            }
        }
    
    }
    return 0;
}


//funzione che mette on e off il server
void toggleServer() {
    char command[10];
    char cmd[10];
    int i;

    fgets(cmd, 10, stdin);
    sscanf(cmd, "%s", command);
    if (strcmp(command, "start") == 0) {
        if(server_on){
            printf("Server già on\n");
            return;
        }
        server_on = true;
        printf("Server on \n");
    } else if (strcmp(command, "stop") == 0) {
        if(!server_on){
            printf("Server già off\n");
            return;
        }
        // prima di mettere off il server devo assicurarmi che non ci siano partite in corso
        if(started){
            printf("Ci sono partite in corso, impossibile spegnere il server\n");
            return;
        }else{
            if(client_connessi > 0){
                //chiudo tutte le connessioni
                for(i=0; i<=fdmax; i++){
                    if(FD_ISSET(i, &master)){
                        close(i);
                        FD_CLR(i, &master);
                    }
                }
            }
            server_on = false;
        }

        printf("Server off \n");
    } else {
        printf("Comando invalido \n\n");
        return;        
    }
}

//funzione per la gestione del socket di comunicazione con il client 
void gestione_client(int sd, char* buf){
    char cmd[10];
    char arg1[DIM_BUFFER];

    //se un client ha terminato la partita, quando l'altro prova a inviare un comando gli invio il comando di fine partita e chiudo la connessione
    if(end_game){
        if(!win){
            strcpy(buf, "ENDNW");
            send_msg(sd, buf);
            printf("Partita terminata senza vittoria\n");
        }else{
            strcpy(buf, "ENDYW");
            send_msg(sd, buf);
            printf("Partita terminata con vittoria\n");
        }
        memset(buf, 0, DIM_BUFFER);
        azzeramento();
        close(sd);
        FD_CLR(sd, &master);
        client_connessi--;
        printf("Chiusura connessione con il client\n");
        return;
    }

    //gestione tempo: se il tempo è scaduto termino la partita
    if(started || timee){
        if((time(NULL) - time_start) > TIME){
            if(started){
                started = false;
                timee = true;
            }else                 
                azzeramento();
            memset(buf, 0, DIM_BUFFER);
            strcpy(buf, "TIMEE");
            printf("Tempo scaduto, partita terminata\n");
            send_msg(sd, buf);
            client_connessi--;
            return;
        }
    }

    //ricevo le informazioni dal client
    memset(arg1, 0, DIM_BUFFER);
    sscanf(buf, "%s %s ", cmd, arg1);
    printf("Comando ricevuto: %s\n", cmd);
    memset(buf, 0, DIM_BUFFER);

    //controllo se comunic è attiva (vuol dire che il giocatore 2 ha inviato un messaggio al server che lo deve inviare al giocatore 1)
    if(comunic){
        //se il client che ha inviato il comando è quello nella stanza 1
        if(sd == room[0].client_sd){
            help_send(sd);
        }
    }

    //ricerca comando
    if(strcmp(cmd, "signup") == 0){
        //gestione signup
        signup(sd);
    } else if(strcmp(cmd, "login") == 0){
        //gestione login
        login(sd);
    } else if(strcmp(cmd, "start") == 0){
        //gestione start
        start(sd);
    } else if(strcmp(cmd, "end") == 0){
        //gestione end
        end(sd);
    } else if(strcmp(cmd, "logout") == 0){
        //gestione logout
        logout(sd);
    } else if(strcmp(cmd, "look") == 0){
        //gestione look
        look(sd, arg1);
    } else if(strcmp(cmd, "take") == 0){
        //gestione take
        take(sd, arg1);
    } else if(strcmp(cmd, "objs") == 0){
        //gestione objs
        objs(sd);
    }else if(strcmp(cmd, "use") == 0){
        //gestione use
        use(sd, arg1);
    }else{                          
        strcpy(buf, "NCOMD");       
        send_msg(sd, buf);
        printf("Comando non valido\n");
    }
    
    if(started)
        info(sd);
    
}

void info(int sd){
    //dopo l'esecuzione di un comando invio i token raccolti, i token ancora da raccogliere ed il tempo rimasto
    char buffer[DIM_BUFFER];
    game->tempo = TIME - (time(NULL) - time_start);
    sprintf(buffer, "\nToken raccolti: %d\nToken rimasti: %d\nTempo rimanente: %02d:%02d\n", game->token, game->token_rimasti, game->tempo/60, game->tempo%60);    
    send_msg(sd, buffer);
    printf("Invio informazioni partita al client\n");
}

void signup(int sd){
    char buffer[DIM_BUFFER];
    char username[20];
    char password[20];
    char user[20];
    char psw[20];
    FILE* fd;
    bool trovato = false;

    //ricevo i dati
    memset(username, 0, 20);
    memset(password, 0, 20);
    recv_msg(sd, buffer);
    sscanf(buffer, "%s %s", username, password);
    
    //apro il file degli utenti (se non esiste lo creo)
    fd = fopen("utenti.txt", "r+");
    if(fd == NULL){
        fd = fopen("utenti.txt", "w");
    }
    //controllo se l'utente è già registrato 
    while(fscanf(fd, "%s %s", user, psw) == 2 && trovato == 0){       
        if(strcmp(user, username) == 0){
            trovato = true;
            strcpy(buffer, "ALREG");
            send_msg(sd, buffer);
            fclose(fd);
            printf("Signup fallito, nome utente già registrato\n");
            return;
        }
    }
    //se non ho trovato il nome utente, allora posso registrare l'utente
        fprintf(fd, "%s\t%s\n", username, password);
        fclose(fd);
        strcpy(buffer, "EXREG");
        send_msg(sd, buffer);
        printf("Utente registrato\n");
} 

void login(int sd){
    char buffer[1024];
    char username[1024];
    char password[1024];
    char user[100];
    char psw[100];
    FILE* fd;
    bool trovato = false;

    //ricevo i dati
    memset(username, 0, DIM_BUFFER);
    memset(password, 0, DIM_BUFFER);
    recv_msg(sd, buffer);
    sscanf(buffer, "%s %s", username, password);

    fd = fopen("utenti.txt", "r");
    if(fd == NULL){
        strcpy(buffer, "NOLOG");
        send_msg(sd, buffer);
        printf("Errore: nessun utente ancora registrato\n");
        return;
        }
    //controllo se l'utente è registrato
    while(fscanf(fd, "%s %s", user, psw) == 2 && trovato == false){
        if(strcmp(user, username) == 0){
            trovato = true;
                fclose(fd);
            break;
        }
    }
    //se non trovato
    if(!trovato){                           
        strcpy(buffer, "NOLOG");
        send_msg(sd, buffer);
        printf("Login fallito, utente inesistente\n");
    }
    //controllo la password
    else if(strcmp(psw, password) != 0){     
        strcpy(buffer, "PWERR");
        send_msg(sd, buffer);
        printf("Login fallito, password errata\n");
    }
    //tutto ok
    else{                                    
        strcpy(buffer, "EXLOG");
        send_msg(sd, buffer);
        printf("Login effettuato\n");
    }
}

//funzione per la gestione dell'entrata nelle stanze e di inizio partita
void start(int sd){
    char buffer[DIM_BUFFER];
    char n[2];
    int n_stanza;                     
    
    //ricevo il dato
    recv_msg(sd, buffer);
    sscanf(buffer, "%s", n);

    if(strcmp(n, "") == 0){
        strcpy(buffer, "NROOM");
        send_msg(sd, buffer);
        printf("Errore: stanza non specificata\n");
        return;
    }

    n_stanza = atoi(n);     //trasformo il numero della stanza in intero
    n_stanza-- ;            //decremento il numero della stanza per accedere all'array

    //inizializzo le strutture di gioco solo quando entro la prima volta
    if(!inizializzate){
        init_struct();
        printf("Le strutture di gioco sono state inizializzate!\n");
    }

    //controllo se la stanza è disponibile
    if(stanza_disponibile(n_stanza)){
        //aggiungo il giocatore alla stanza (metto il socket del client nella struttura della stanza) ed incremento il numero di client connessi
        room[n_stanza].client_sd = sd;        
        client_connessi++;                   
        printf("Client connessi: %d\n", client_connessi);

        //avvio la partita se ho 2 client connessi
        if(client_connessi == 2){
            started = true;
            time_start = time(NULL);
            invio_start(sd, n_stanza);
            strcpy(buffer, "START");
            send_msg(sd, buffer);
            printf("Stanza %d disponibile e partita iniziata \n", n_stanza+1);
            return;
        }
        strcpy(buffer, "PROOM");
        send_msg(sd, buffer);
        printf("Stanza %d disponibile\n", n_stanza+1);
    }
    else{
        strcpy(buffer, "NROOM");
        send_msg(sd, buffer);
        printf("Stanza %d non disponibile\n", n_stanza+1);
    }
}

//funzione che controlla se la stanza è disponibile
bool stanza_disponibile(int n){
    if(room[n].client_sd == -1)
        return true;
    return false;
}

//invio il comando "start modificato" anche all'altro client se questo è già in stanza
void invio_start(int sd, int n_stanza){
    int i;
    for(i = 0; i < 2; i++){
        if(room[i].client_sd != -1 && room[i].client_sd != sd){
            char buffer[1024];
            strcpy(buffer, "STARM");
            send_msg(room[i].client_sd, buffer);
            printf("Invio comando STARM al client %d\n", i+1);
            info(room[i].client_sd);
        }
    }
}

//funzione che fa finire la partita e chiude la connessione con il client
void end(int sd){
    char buffer[DIM_BUFFER];
    azzeramento();
    end_game = true;                                //variabile per terminare la partita anche nell'altro client
    
    //chiudo i socket che erano in ascolto
    strcpy(buffer, "ENDNW");
    send_msg(sd, buffer);
    printf("L'utente ha chiuso la partita\n");
    memset(buffer, 0, DIM_BUFFER);
    close(sd);
    FD_CLR(sd, &master);
    client_connessi--;
}


void logout(int sd){
    char buffer[1024];
    //per fare logout non ci deve essere una partita in corsa
    if(started){
        strcpy(buffer, "NOLGT");
        send_msg(sd, buffer);
        printf("Impossibile fare logout, partita in corso\n");
        return;
    }
    strcpy(buffer, "EXLGT");
    send_msg(sd, buffer);
    printf("Logout effettuato\n");

}

//funzione per l'inizializzazione delle strutture di gioco
void init_struct(){
    //inizializzo la strutture delle stanze
    room[0].client_sd = -1;
    room[1].client_sd = -1;
    
    //descrizione di partenza
    strcpy(room[0].descrizione, "Dietro di te si è appena chiusa la porta dello studio, che ha accanto un **tastierino**. Sulla ++scrivania++ in mezzo alla stanza c'è un **laptop**; dietro la scrivania c'è una ++libreria++ con tanti libri ed una **fotografia**. Sulla parete sinistra si trova una **targa** commemorativa appesa al muro mentre sulla parete destra una **bandiera**.\n");
    strcpy(room[1].descrizione, "Sei in una piccola stanza con una ++scrivania++ sul lato destro con sopra un **pc**. In fondo c'è la porta per lo studio del professore ed accanto un **quadro**.\n");
    
    //locazioni di entrambe le stanze
    strcpy(room[0].locazioni[0].nome, "scrivania");
    strcpy(room[0].locazioni[0].descrizione, "La scrivania è in legno antico. Vi sono un **laptop** ed alcuni fogli accanto.\n");

    strcpy(room[0].locazioni[1].nome, "libreria");
    strcpy(room[0].locazioni[1].descrizione, "La libreria è piena zeppa di libri di ambito accademico e tra questi si trova anche una **fotografia** che raffigura il professore.\n");

    strcpy(room[1].locazioni[0].nome, "scrivania");
    strcpy(room[1].locazioni[0].descrizione, "Una scrivania molto disordinata con un **pc** acceso al centro.\n");

    //oggetti della stanza del professore
    strcpy(room[0].oggetti[0].nome, "tastierino");
    strcpy(room[0].oggetti[0].descrizione, "Un tastierino numerico con un grande tasto di conferma in basso, propabilmente serve per aprire la porta...\n");
    strcpy(room[0].oggetti[0].desc_bloccato, "Oggetto **tastierino** bloccato. Risolvi l'enigma!\n");
    strcpy(room[0].oggetti[0].indizio, "Hai raccolto il tastierino, c'è un grande tasto verde che sembra essere il tasto di conferma...\n");
    room[0].oggetti[0].preso = false;
    room[0].oggetti[0].bloccato = true;
    room[0].oggetti[0].enigma = 0;

    strcpy(room[0].oggetti[1].nome, "laptop");
    strcpy(room[0].oggetti[1].descrizione, "Un laptop con un pò di polvere sopra, sembra che non venga utilizzato da un pò...\n");
    strcpy(room[0].oggetti[1].desc_bloccato, "Oggetto **laptop** bloccato. Risolvi l'enigma!\n");
    strcpy(room[0].oggetti[1].indizio, "Hai raccolto il laptop, forse qualcuno proverà a contattarti per aiutarati ad uscire...\n");
    room[0].oggetti[1].preso = false;
    room[0].oggetti[1].bloccato = true;
    room[0].oggetti[1].enigma = 1;

    strcpy(room[0].oggetti[2].nome, "fotografia");
    strcpy(room[0].oggetti[2].descrizione, "Una fotografia incorniciata senza un briciolo di polvere sopra, dove il professore viene premiato per qualcosa.\n");
    strcpy(room[0].oggetti[2].desc_bloccato, "");
    strcpy(room[0].oggetti[2].indizio, "Prendendo la fotografia noti che nell'angolo destro della cornice vi è inciso nel legno il numero 30. \n");
    room[0].oggetti[2].preso = false;
    room[0].oggetti[2].bloccato = false;
    room[0].oggetti[2].enigma = -1;

    strcpy(room[0].oggetti[3].nome, "targa");
    strcpy(room[0].oggetti[3].descrizione, "Una targa commemorativa di C.N.U.C.E.\n");
    strcpy(room[0].oggetti[3].desc_bloccato, "");
    strcpy(room[0].oggetti[3].indizio, "Guardando la targa in controluce prima di metterla nello zaino vedi che in alcune zone appaiono dei caratteri, gli unici che si leggono bene sono 04.\n");
    room[0].oggetti[3].preso = false;
    room[0].oggetti[3].bloccato = false;
    room[0].oggetti[3].enigma = -1;

    strcpy(room[0].oggetti[4].nome, "bandiera");
    strcpy(room[0].oggetti[4].descrizione, "Una bandiera rossa con la croce di Pisa nel mezzo e l'asta dorata.\n");
    strcpy(room[0].oggetti[4].desc_bloccato, "");
    strcpy(room[0].oggetti[4].indizio, "Mentre arrotoli la bandiera alla sua asta noti che sulla punta dell'asta c'è scritto 86 con un pennarello nero, chissà cosa significa…\n ");
    room[0].oggetti[4].preso = false;
    room[0].oggetti[4].bloccato = false;
    room[0].oggetti[4].enigma = -1;

    //oggetti della stanza del segretario
    strcpy(room[1].oggetti[0].nome, "pc");
    strcpy(room[1].oggetti[0].descrizione, "Un pc acceso che però ora non sembra avere un'utilità...\n");
    strcpy(room[1].oggetti[0].desc_bloccato, "Oggetto **pc** bloccato!\n");
    strcpy(room[1].oggetti[0].indizio, "Hai raccolto il pc, ora che si è sbloccato puoi aiutare l'altro giocatore chiuso nella stanza del professore!\n Puoi inviargli un solo messaggio prima che la connessione venga interrotta!!!\n");
    room[1].oggetti[0].preso = false;
    room[1].oggetti[0].bloccato = true;
    room[1].oggetti[0].enigma = -1;

    strcpy(room[1].oggetti[1].nome, "quadro");
    strcpy(room[1].oggetti[1].descrizione, "Un quadro che risalta subito all'occhio, raffigura una prima pagina di giornale, con titolo “Installato il primo nodo Internet a Pisa!” e sotto un lungo articolo, però la data del giornale è stata cancellata, chissà perchè...\n");
    strcpy(room[1].oggetti[1].desc_bloccato, "");
    strcpy(room[1].oggetti[1].indizio, "Hai raccolto il quadro\n");
    room[1].oggetti[1].preso = false;
    room[1].oggetti[1].bloccato  = false;
    room[1].oggetti[1].enigma = -1;

    //inizializzo gli enigmi
    strcpy(room[0].enigmi[0].domanda, "Digitare la password corretta:");
    strcpy(room[0].enigmi[0].risposta, "300486");
    strcpy(room[0].enigmi[1].domanda, "Qual è il nome della prima rete di calcolatori nel mondo? A)Minitel B)Arpanet C)Mosaic D)DARPA\n");
    strcpy(room[0].enigmi[1].risposta, "B");

    //inizializzo gli interi 
    room[0].n_loc = 2;
    room[0].n_obj = 5;
    room[1].n_loc = 1;
    room[1].n_obj = 2;
    room[0].zaino[0] = -1;
    room[0].zaino[1] = -1;
    room[0].zaino[2] = -1;
    room[0].zaino[3] = -1;
    room[0].zaino[4] = -1;
    room[1].zaino[0] = -1;
    room[1].zaino[1] = -1;
    room[1].zaino[2] = -1;
    room[1].zaino[3] = -1;
    room[1].zaino[4] = -1;
    room[0].obj_zaino = 0;
    room[1].obj_zaino = 0;


    //partita
    game->token = 0;
    game->token_rimasti = 1;
    game->tempo = 600;        

    //inizializzo alcune variabili di controllo
    end_game = false;
    started = false;
    inizializzate = true;
    win = false;
        
}

//funzione che gestisce il comando look
void look(int sd, char* arg){
    char buffer[DIM_BUFFER];
    int l, o = -1;
    int n = search_room(sd);      
    
    //se 'arg' è vuoto, allora invio la descrizione della stanza in cui mi trovo
    if(strcmp(arg, "") == 0){
        //al client devo prima dirgli che sta arrivando una descrizione, poi mandargliela
        strcpy(buffer, "DESCR");
        send_msg(sd, buffer);
        memset(buffer, 0, DIM_BUFFER);          
        strcpy(buffer, room[n].descrizione);
        send_msg(sd, buffer);
        printf("Invio descrizione stanza al client\n");
        return;
    }

    //controllo se arg è una location oppure un oggetto
    l = loc(n, arg);
    o = object(n, arg);

    //se non ho riscontro allora ha sbagliato a scrivere
    if(l == -1 && o == -1){
        strcpy(buffer, "WRLOK");
        send_msg(sd, buffer);
        printf("Errore in scrittura dell'argomento del comando look\n");
        return;
    }

    strcpy(buffer, "DESCR");
    send_msg(sd, buffer);
    memset(buffer, 0, DIM_BUFFER);
    if(o != -1){
        //se sono qui 'arg' è un oggetto
        strcpy(buffer, room[n].oggetti[o].descrizione);
        send_msg(sd, buffer);
        printf("Invio descrizione oggetto '%s' al client\n", room[n].oggetti[o].nome);
        return;
    }    
    //se sono qui 'arg' è una location   
    strcpy(buffer, room[n].locazioni[l].descrizione);
    send_msg(sd, buffer);
    printf("Invio descrizione location '%s' al client\n", room[n].locazioni[l].nome);
    return;
}

//funzione che restituisce l'indice della stanza in cui si trova il client
int search_room(int sd){
    int i;
    for(i = 0; i < 2; i++){
        if(room[i].client_sd == sd)
            return i;
    }                               
    return -1;
}

//funzione che gestisce il comando take
void take(int sd, char* obj){
    char buffer[DIM_BUFFER];
    char risposta[DIM_BUFFER];
    int n = search_room(sd);
    int o = object(n, obj);
    int e;                      //indice dell'enigma
    int z;                      //indice dello zaino

    //se non metto un argomento allora errore
    if(strcmp(obj, "") == 0){
        strcpy(buffer, "TKNOO");
        send_msg(sd, buffer);
        printf("Errore in scrittura dell'argomento del comando take\n");
        return;
    }

    //se scrivo male l'oggetto oppure questo non è nella stanza allora errore
    if(o == -1){
        strcpy(buffer, "WRTAK");
        send_msg(sd, buffer);
        printf("Errore: l'oggetto specificato non si trova nella stanza\n");
        return;
    }

    //se l'oggetto è già stato raccolto invio un messaggio al client
    if(room[n].oggetti[o].preso){
        strcpy(buffer, "JINBK");
        send_msg(sd, buffer);
        printf("Oggetto già raccolto\n");
        return;
    }

    e = room[n].oggetti[o].enigma;

    //se l'oggetto è bloccato allora invio la descrizione bloccata
    if(room[n].oggetti[o].bloccato){
        if(e == -1){
            strcpy(buffer, "DESCR");
            send_msg(sd, buffer);
            memset(buffer, 0, DIM_BUFFER);
            strcpy(buffer, room[n].oggetti[o].desc_bloccato);
            send_msg(sd, buffer);
            printf("Invio descrizione bloccata dell'oggetto '%s'\n", room[n].oggetti[o].nome);
            return;
        }
        //se l'oggetto è bloccato perchè c'è un enigma allora lo risolvo
        strcpy(buffer, "ENIGM");
        send_msg(sd, buffer);
        memset(buffer, 0, DIM_BUFFER);
        strcpy(buffer, room[n].oggetti[o].desc_bloccato);
        printf("Invio descrizione bloccata dell'oggetto '%s'\n", room[n].oggetti[o].nome);
        send_msg(sd, buffer);
        memset(buffer, 0, DIM_BUFFER);
        strcpy(buffer, room[n].enigmi[e].domanda);       //faccio la domanda
        send_msg(sd, buffer);
        printf("Invio enigma dell'oggetto '%s'\n", room[n].oggetti[o].nome);
        memset(buffer, 0, DIM_BUFFER);
        recv_msg(sd, buffer);                            //ricevo la risposta
        memset(risposta, 0, DIM_BUFFER);
        sscanf(buffer, "%s", risposta);

        //se la risposta è corretta sblocco l'oggetto e lo notifico al client
        if(strcmp(risposta, room[n].enigmi[e].risposta) == 0){
            room[n].oggetti[o].bloccato = false;

            //se l'oggetto in questione era il laptop allora sblocco il pc della stanza del segretario
            if(strcmp(obj, "laptop") == 0){
                room[1].oggetti[0].bloccato = false;        //ora il pc della stanza del segretario può essere utilizzato per iniziare una conversazione            
            }
            memset(buffer, 0, DIM_BUFFER);            
            strcpy(buffer, "RISOK");
            send_msg(sd, buffer);
            printf("Risposta corretta\n");
            return;
        }
        //se la risposta è sbagliata lo notifico al client
        memset(buffer, 0, DIM_BUFFER);
        strcpy(buffer, "RISNO");
        send_msg(sd, buffer);
        printf("Risposta errata\n");
        return;
    }

    //se l'oggetto non è bloccato allora lo metto nello zaino se c'è posto (e mentre lo metto nello zaino invio al client la descrizione con l'indizio)
    if(room[n].obj_zaino < 5){
        //prendo l'indice dello zaino
        z = room[n].obj_zaino;
        //metto l'oggetto nello zaino
        room[n].zaino[z] = o;   
        room[n].obj_zaino++;    
        room[n].oggetti[o].preso = true;    //metto l'oggetto come preso
        strcpy(buffer, "DESCR");    
        send_msg(sd, buffer);
        memset(buffer, 0, DIM_BUFFER);
        strcpy(buffer, room[n].oggetti[o].indizio);     //invio l'indizio se ve ne è uno, altrimenti dico che ho raccolto l'oggetto
        send_msg(sd, buffer);
        printf("Invio indizio dell'oggetto '%s'\n", room[n].oggetti[o].nome);
        return;
    } else{
        //se lo zaino è pieno allora non posso mettere l'oggetto
        strcpy(buffer, "FULLB");
        send_msg(sd, buffer);
        printf("Zaino pieno\n");
        return;
    }
}

//funzione che dato il nome della location mi restituisce l'indice
int loc(int n, char* arg){
    int l = room[n].n_loc;
    int i;
    for(i = 0; i < l; i++){
        if(strcmp(room[n].locazioni[i].nome, arg) == 0)
            return i;
    }
    return -1;
}

//funzione che dato il nome dell'oggetto mi restituisce l'indice
int object(int n, char* arg){
    int o = room[n].n_obj;
    int i;
    for(i = 0; i < o; i++){
        if(strcmp(room[n].oggetti[i].nome, arg) == 0)
            return i;
    }
    return -1;
}

//funzione che gestisce il comando objs
void objs(int sd){
    char buffer[DIM_BUFFER];
    int n = search_room(sd);        //prendo il numero della stanza
    int o = room[n].obj_zaino;      //prendo il numero di oggetti nello zaino
    int i;
    int z;

    //se non ho oggetti nello zaino
    if(o == 0){
        memset(buffer, 0, DIM_BUFFER);
        strcpy(buffer, "NOOBK");
        send_msg(sd, buffer);
        printf("Nessun oggetto nello zaino\n");
        return;
    }

    //se ho oggetti nello zaino
    strcpy(buffer, "OBJET");
    send_msg(sd, buffer);
    memset(buffer, 0, DIM_BUFFER);

    //scrivo in maniera formattata i dati nel buffer e poi li invio al client
    for(i = 0; i < o; i++){
        z = room[n].zaino[i];
        sprintf(buffer + strlen(buffer), "%s\n", room[n].oggetti[z].nome);
    }
    send_msg(sd, buffer);
    printf("Invio oggetti nello zaino al client\n");
    memset(buffer, 0, DIM_BUFFER);
    return;
}

//funzione che gestisce il comando use
void use(int sd, char* arg1){
    //controllo di avere l'oggetto nello zaino
    char buffer[DIM_BUFFER];
    int n = search_room(sd);
    bool trovato = search_obj(n, arg1);

    if(strcmp(arg1, "") == 0){
        strcpy(buffer, "TKNOO");        //utilizzo il comando della take 
        send_msg(sd, buffer);
        printf("Errore in scrittura dell'argomento del comando use\n");
        return;
    }

    if(!trovato){
        strcpy(buffer, "NOOBJ");
        send_msg(sd, buffer);
        printf("Errore: l'oggetto specificato non si trova nello zaino\n");
        return;
    }

    if(!(strcmp(arg1, "tastierino") == 0 || strcmp(arg1, "pc") == 0)){
        strcpy(buffer, "NOUSE");
        send_msg(sd, buffer);
        printf("Errore: l'oggetto specificato non ha un uso\n");
        return;
    }
    //se arrivo qui allora il giocatore ha selezionato il tastierino o il pc (stanza seg.)
    //se utilizzo il tastierino vinco
    if(strcmp(arg1, "tastierino") == 0){
        azzeramento();
        end_game = true;                //il gioco è finito
        win = true;                     //ho vinto
        game->token_rimasti --;
        game->token ++;
        strcpy(buffer, "ENDYW");
        send_msg(sd, buffer);
        memset(buffer, 0, DIM_BUFFER);
        printf("I client hanno vinto!\n");
        close(sd);
        FD_CLR(sd, &master);
        client_connessi --;             //decremento il numero di client connessi
        return;
    }

    //se utilizzzo il pc il giocatore 2 (stanza seg.) può parlare col giocatore 1 (stanza prof.)
    if(strcmp(arg1, "pc") == 0){
        //se l'altro giocatore ha sbloccato il laptop allora posso utilizzare il pc (ma solo una volta)
        if(!use_pc){
            help_recive(sd, buffer);
        } 
    }
}

//funzione che controlla se l'oggetto è nello zaino
bool search_obj(int n, char* obj){
    int o = room[n].obj_zaino;
    int* r = &(room[n].zaino[0]);
    int i;
    for(i = 0; i < o; i++){
        if(strcmp(room[n].oggetti[r[i]].nome, obj) == 0)
            return true;
    }
    return false;
}

//funzione per l'azzeramento delle variabili di controllo
void azzeramento(){
    inizializzate = false;
    end_game = false;
    started = false;
    win = false;
    timee = false;
    use_pc = false;
    comunic = false;       
}

//funzione che permette al client nella stanza 2 di inviare un messaggio al server, che al momento opportuno lo invierà al client nella stanza 1
void help_recive(int sd, char* buffer){
    strcpy(buffer, "USEPC");        
    send_msg(sd, buffer);
    use_pc = true;
    comunic = true;
    memset(buffer, 0, DIM_BUFFER);
    recv_msg(sd, buffer);               //ricevo il messaggio dal client 2
    strcpy(msg_client, buffer);  
}

void help_send(int sd){
    char buf[DIM_BUFFER];
    //invio il messaggio al client 1 interrompendo il comando che aveva inviato
    memset(buf, 0, DIM_BUFFER);
    strcpy(buf, "MSGCL");
    send_msg(sd, buf);       
    memset(buf, 0, DIM_BUFFER);
    strcpy(buf, msg_client);
    send_msg(sd, buf);       
    printf("Messaggio del client 2 inviato al client 1\n");
    info(sd);
    comunic = false;
    return;    
}