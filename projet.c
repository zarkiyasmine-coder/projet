/*
    PROJET MINI-SUPERMARCHE
    =======================================================

 Dans notre code vous trouverez:
    - Produits: liste chaînée + table de hachage (recherche rapide par ID)
        * Affichage trié ou non
        * Tri alphabétique par NOM (A->Z)
        * Recherche: ID / NOM / ID+NOM
    - Clients: ABR (arbre binaire de recherche) par ID
    - File d'attente: file chaînée (clients en attente)
    - Historique: pile (transactions confirmées/ou non)
    - Caisse: panier temporaire + confirmation/annulation +update stock
        * Annulation => stock restauré, rien sauvegardé, rien dans historique, pas de ticket
        * Confirmation => ticket détaillé + historique + sauvegardes fichiers

    Formats fichiers:
    - produits.txt   : id|nom|prix|quantite
    - clients.txt    : id|nom|totalDepense
    - historique.txt : idClient|idProduit|quantite|total|date
    - tickets        : ticket_<idClient>.txt (dossier TICKETS_FOLDER)
*/

#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TAILLE_TABLE 13

#define PRODUITS_PATH  "C:\\\\Users\\\\houda\\\\OneDrive\\\\Desktop\\\\S5 GI\\\\INFO C\\\\PROJET\\\\produits.txt"
#define CLIENTS_PATH   "C:\\\\Users\\\\houda\\\\OneDrive\\\\Desktop\\\\S5 GI\\\\INFO C\\\\PROJET\\\\clients.txt"
#define HISTO_PATH     "C:\\\\Users\\\\houda\\\\OneDrive\\\\Desktop\\\\S5 GI\\\\INFO C\\\\PROJET\\\\historique.txt"
#define TICKETS_FOLDER "C:\\\\Users\\\\houda\\\\OneDrive\\\\Desktop\\\\S5 GI\\\\INFO C\\\\PROJET\\\\TICKET\\\\"
/* ============================
   STRUCTURES
   ============================ */

/* --- Produits: liste chaînée --- */
typedef struct Produit {
    int id;
    char nom[30];
    float prix;
    int quantite;
    struct Produit *suivant;
} Produit;

/* --- Table de hachage: pointeurs vers noeuds Produit --- */
typedef struct {
    Produit *table[TAILLE_TABLE];
} TableHachage;

/* --- Clients: ABR --- */
typedef struct Client {
    int id;
    char nom[30];
    float totalDepense;
    struct Client *gauche;
    struct Client *droite;
} Client;

/* --- File d'attente (clients) --- */
typedef struct ClientFile {
    int idClient;
    struct ClientFile *suivant;
} ClientFile;

typedef struct {
    ClientFile *debut;
    ClientFile *fin;
} FileAttente;

/* --- Historique: pile de transactions --- */
typedef struct Transaction {
    int idClient;
    int idProduit;
    int quantite;
    float total;       /* sous-total de la ligne */
    char date[20];
    struct Transaction *suivant;
} Transaction;

typedef struct {
    Transaction *sommet;
} PileTransactions;

/* --- Panier: une ligne d'achat (pour ticket et annulation) --- */
typedef struct {
    int idProduit;
    char nom[30];
    int quantite;
    float prixUnitaire;
    float sousTotal;
} LignePanier;

/* ============================
   PROTOTYPES
   ============================ */

/* Produits */
void initProduits(Produit **liste, TableHachage *th);
int hachage(int id);
void reconstruireTableHachage(Produit *liste, TableHachage *th);
Produit* creerProduit(int id, const char *nom, float prix, int quantite);
void afficherProduits(Produit *liste);

Produit* rechercherProduitParID(TableHachage *th, int id);
Produit* rechercherProduitParNom(Produit *liste, const char *nom);
Produit* rechercherProduitParIdEtNom(TableHachage *th, int id, const char *nom);
void menuRechercheProduit3Options(Produit *liste, TableHachage *th);

void ajouterProduit(Produit **liste, TableHachage *th);
void modifierProduit(TableHachage *th);
void supprimerProduit(Produit **liste, TableHachage *th);
void chargerProduits(Produit **liste, TableHachage *th);
void sauvegarderProduits(Produit *liste);

/* Tri produits */
void swapProduitData(Produit *a, Produit *b);
void trierProduitsParNom(Produit *liste);
void afficherProduitsChoix(Produit *liste, TableHachage *th);

/* Clients (ABR) */
Client* insererClient(Client *racine, int id, const char *nom, float totalDepense);
Client* rechercherClientParID(Client *racine, int id);
void afficherClientsInfixe(Client *racine);
Client* minimumClient(Client *racine);
Client* supprimerClient(Client *racine, int id);
Client* chargerClientsDepuisFichier(void);
void sauvegarderClientsDansFichier(Client *racine);
void sauvegarderClientsInfixe(FILE *fp, Client *racine);
void libererClients(Client *racine);

/* File d'attente */
void initFile(FileAttente *f);
int fileVide(FileAttente *f);
void enfilerClient(FileAttente *f, int idClient);
int defilerClient(FileAttente *f);
void afficherFile(FileAttente *f);

/* Historique (pile) */
void initPile(PileTransactions *pile);
int pileVide(PileTransactions *pile);
void pushTransaction(PileTransactions *pile, int idClient, int idProduit, int quantite, float total);
void afficherHistorique(PileTransactions *pile);
void sauvegarderHistorique(PileTransactions *pile);
void chargerHistorique(PileTransactions *pile);

/* Ticket */
void genererTicket(int idClient,
                   LignePanier panier[],
                   int nbLignes,
                   float totalFinal);

/* Caisse */
void passageEnCaisse(FileAttente *file,
                     Produit **listeProduits,
                     TableHachage *th,
                     Client *racineClients,
                     PileTransactions *pile);

/* Menus */
void menuProduits(Produit **listeProduits, TableHachage *th);
void menuClients(Client **racineClients);

/* ============================
   PRODUITS - IMPLEMENTATION
   ============================ */

void initProduits(Produit **liste, TableHachage *th) {
    *liste = NULL;
    for (int i = 0; i < TAILLE_TABLE; i++) th->table[i] = NULL;
}

int hachage(int id) {
    return id % TAILLE_TABLE;
}

/* Reconstruit la table de hachage à partir de la liste chaînée */
void reconstruireTableHachage(Produit *liste, TableHachage *th) {
    for (int i = 0; i < TAILLE_TABLE; i++) th->table[i] = NULL;

    Produit *p = liste;
    while (p != NULL) {
        int index = hachage(p->id);
        int start = index;

        while (th->table[index] != NULL) {
            index = (index + 1) % TAILLE_TABLE;
            if (index == start) {
                printf("Table de hachage pleine, insertion impossible.\n");
                return;
            }
        }
        th->table[index] = p;
        p = p->suivant;
    }
}

Produit* creerProduit(int id, const char *nom, float prix, int quantite) {
    Produit *p = (Produit*)malloc(sizeof(Produit));
    if (!p) { printf("Erreur malloc Produit.\n"); exit(EXIT_FAILURE); }
    p->id = id;
    strncpy(p->nom, nom, sizeof(p->nom) - 1);
    p->nom[sizeof(p->nom) - 1] = '\0';
    p->prix = prix;
    p->quantite = quantite;
    p->suivant = NULL;
    return p;
}

void afficherProduits(Produit *liste) {
    printf("\n=== Liste des produits ===\n");
    if (!liste) { printf("(Aucun produit)\n"); return; }

    for (Produit *p = liste; p != NULL; p = p->suivant) {
        printf("ID:%d | Nom:%s | Prix:%.2f | Stock:%d\n",
               p->id, p->nom, p->prix, p->quantite);
    }
}

/* Recherche produit par ID via table de hachage */
Produit* rechercherProduitParID(TableHachage *th, int id) {
    int index = hachage(id);
    int start = index;

    while (th->table[index] != NULL) {
        if (th->table[index]->id == id) return th->table[index];
        index = (index + 1) % TAILLE_TABLE;
        if (index == start) break;
    }
    return NULL;
}

/* Recherche produit par NOM via parcours liste chaînée */
Produit* rechercherProduitParNom(Produit *liste, const char *nom) {
    for (Produit *p = liste; p != NULL; p = p->suivant) {
        if (strcmp(p->nom, nom) == 0) return p;
    }
    return NULL;
}

/* Recherche produit par ID + NOM  */
Produit* rechercherProduitParIdEtNom(TableHachage *th, int id, const char *nom) {
    Produit *p = rechercherProduitParID(th, id);
    if (!p) return NULL;
    if (strcmp(p->nom, nom) == 0) return p;
    return NULL;
}

void menuRechercheProduit3Options(Produit *liste, TableHachage *th) {
    int choix;
    printf("\n=== Recherche de produit ===\n");
    printf("1) Rechercher par ID\n");
    printf("2) Rechercher par NOM\n");
    printf("3) Rechercher par ID ET NOM\n");
    printf("Votre choix : ");
    scanf("%d", &choix);

    Produit *p = NULL;

    if (choix == 1) {
        int id;
        printf("ID du produit : ");
        scanf("%d", &id);
        p = rechercherProduitParID(th, id);

    } else if (choix == 2) {
        char nom[30];
        printf("Nom du produit : ");
        scanf("%29s", nom);
        p = rechercherProduitParNom(liste, nom);

    } else if (choix == 3) {
        int id;
        char nom[30];
        printf("ID du produit : ");
        scanf("%d", &id);
        printf("Nom du produit : ");
        scanf("%29s", nom);
        p = rechercherProduitParIdEtNom(th, id, nom);

    } else {
        printf("Choix invalide.\n");
        return;
    }

    if (p) {
        printf(" Produit trouve : ID:%d | Nom:%s | Prix:%.2f | Stock:%d\n",
               p->id, p->nom, p->prix, p->quantite);
    } else {
        printf("Produit introuvable.\n");
    }
}

void ajouterProduit(Produit **liste, TableHachage *th) {
    int id, quantite;
    float prix;
    char nom[30];

    printf("\n=== Ajout d'un produit ===\n");
    printf("ID : "); scanf("%d", &id);

    if (rechercherProduitParID(th, id) != NULL) {
        printf("Un produit avec cet ID existe deja.\n");
        return;
    }

    printf("Nom : "); scanf("%29s", nom);
    printf("Prix : "); scanf("%f", &prix);
    printf("Quantite : "); scanf("%d", &quantite);

    Produit *p = creerProduit(id, nom, prix, quantite);
    p->suivant = *liste;   /* insertion en tête */
    *liste = p;

    reconstruireTableHachage(*liste, th);
    printf("Produit ajoute.\n");
}

/* Modifier sans changer l'ID  */
void modifierProduit(TableHachage *th) {
    int id;
    printf("\n=== Modifier un produit ===\n");
    printf("ID : "); scanf("%d", &id);

    Produit *p = rechercherProduitParID(th, id);
    if (!p) { printf("Produit introuvable.\n"); return; }

    printf("Nouveau nom (%s) : ", p->nom);
    scanf("%29s", p->nom);
    printf("Nouveau prix (%.2f) : ", p->prix);
    scanf("%f", &p->prix);
    printf("Nouvelle quantite (%d) : ", p->quantite);
    scanf("%d", &p->quantite);

    printf("Produit modifie.\n");
}

void supprimerProduit(Produit **liste, TableHachage *th) {
    int id;
    printf("\n=== Supprimer un produit ===\n");
    printf("ID : "); scanf("%d", &id);

    Produit *cur = *liste, *prev = NULL;
    while (cur != NULL && cur->id != id) {
        prev = cur;
        cur = cur->suivant;
    }
    if (!cur) { printf("Produit introuvable.\n"); return; }

    if (!prev) *liste = cur->suivant;
    else prev->suivant = cur->suivant;

    free(cur);
    reconstruireTableHachage(*liste, th);
    printf("Produit supprime.\n");
}

void chargerProduits(Produit **liste, TableHachage *th) {
    FILE *f = fopen(PRODUITS_PATH, "r");
    if (!f) {
        printf("Impossible d'ouvrir %s (premier lancement ? OK)\n", PRODUITS_PATH);
        return;
    }

    int id, quantite;
    float prix;
    char nom[30];

    while (fscanf(f, "%d|%29[^|]|%f|%d\n", &id, nom, &prix, &quantite) == 4) {
        Produit *p = creerProduit(id, nom, prix, quantite);
        p->suivant = *liste;
        *liste = p;
    }
    fclose(f);

    reconstruireTableHachage(*liste, th);
    printf("Produits charges.\n");
}

void sauvegarderProduits(Produit *liste) {
    FILE *f = fopen(PRODUITS_PATH, "w");
    if (!f) { printf("Impossible d'ecrire %s\n", PRODUITS_PATH); return; }

    for (Produit *p = liste; p != NULL; p = p->suivant) {
        fprintf(f, "%d|%s|%.2f|%d\n", p->id, p->nom, p->prix, p->quantite);
    }
    fclose(f);
    printf("Produits sauvegardes.\n");
}

/* Swap de TOUTES les données de deux noeuds  */
void swapProduitData(Produit *a, Produit *b) {
    int idTmp = a->id; a->id = b->id; b->id = idTmp;

    char nomTmp[30];
    strcpy(nomTmp, a->nom);
    strcpy(a->nom, b->nom);
    strcpy(b->nom, nomTmp);

    float prixTmp = a->prix; a->prix = b->prix; b->prix = prixTmp;

    int qTmp = a->quantite; a->quantite = b->quantite; b->quantite = qTmp;
}

/* Bubble sort sur liste chaînée par NOM */
void trierProduitsParNom(Produit *liste) {
    if (!liste) return;

    int swapped;
    Produit *ptr1;
    Produit *lptr = NULL;

    do {
        swapped = 0;
        ptr1 = liste;
        while (ptr1->suivant != lptr) {
            if (strcmp(ptr1->nom, ptr1->suivant->nom) > 0) {
                swapProduitData(ptr1, ptr1->suivant);
                swapped = 1;
            }
            ptr1 = ptr1->suivant;
        }
        lptr = ptr1;
    } while (swapped);
}

/* Afficher produits triés ou non */
void afficherProduitsChoix(Produit *liste, TableHachage *th) {
    int choix;
    printf("\nAfficher la liste :\n");
    printf("1) Non triee\n");
    printf("2) Triee par NOM (ordre alphabetique A->Z)\n");
    printf("Votre choix : ");
    scanf("%d", &choix);

    if (choix == 2) {
        trierProduitsParNom(liste);
        /* Comme on swap les IDs, on reconstruit la table de hachage */
        reconstruireTableHachage(liste, th);
    }

    afficherProduits(liste);
}

/* ============================
   CLIENTS (ABR) - IMPLEMENTATION
   ============================ */

static Client* creerClient(int id, const char *nom, float totalDepense) {
    Client *c = (Client*)malloc(sizeof(Client));
    if (!c) { printf("Erreur malloc Client.\n"); exit(EXIT_FAILURE); }

    c->id = id;
    strncpy(c->nom, nom, sizeof(c->nom) - 1);
    c->nom[sizeof(c->nom) - 1] = '\0';

    c->totalDepense = totalDepense;
    c->gauche = NULL;
    c->droite = NULL;

    return c;
}

Client* insererClient(Client *racine, int id, const char *nom, float totalDepense) {
    if (!racine) return creerClient(id, nom, totalDepense);

    if (id < racine->id)
        racine->gauche = insererClient(racine->gauche, id, nom, totalDepense);
    else if (id > racine->id)
        racine->droite = insererClient(racine->droite, id, nom, totalDepense);
    else
        printf("Client ID %d existe deja (ignore).\n", id);

    return racine;
}

Client* rechercherClientParID(Client *racine, int id) {
    if (!racine || racine->id == id) return racine;
    if (id < racine->id) return rechercherClientParID(racine->gauche, id);
    return rechercherClientParID(racine->droite, id);
}

void afficherClientsInfixe(Client *racine) {
    if (!racine) return;
    afficherClientsInfixe(racine->gauche);
    printf("ID:%d | Nom:%s | Total:%.2f\n", racine->id, racine->nom, racine->totalDepense);
    afficherClientsInfixe(racine->droite);
}

Client* minimumClient(Client *racine) {
    if (!racine) return NULL;
    while (racine->gauche) racine = racine->gauche;
    return racine;
}

Client* supprimerClient(Client *racine, int id) {
    if (!racine) return NULL;

    if (id < racine->id) racine->gauche = supprimerClient(racine->gauche, id);
    else if (id > racine->id) racine->droite = supprimerClient(racine->droite, id);
    else {
        /* 0 ou 1 enfant */
        if (!racine->gauche) {
            Client *tmp = racine->droite;
            free(racine);
            return tmp;
        }
        if (!racine->droite) {
            Client *tmp = racine->gauche;
            free(racine);
            return tmp;
        }
        /* 2 enfants */
        Client *tmp = minimumClient(racine->droite);
        racine->id = tmp->id;
        strcpy(racine->nom, tmp->nom);
        racine->totalDepense = tmp->totalDepense;
        racine->droite = supprimerClient(racine->droite, tmp->id);
    }
    return racine;
}

Client* chargerClientsDepuisFichier(void) {
    FILE *fp = fopen(CLIENTS_PATH, "r");
    if (!fp) {
        printf("Impossible d'ouvrir %s (premier lancement ? OK)\n", CLIENTS_PATH);
        return NULL;
    }

    Client *racine = NULL;
    int id;
    char nom[30];
    float total;

    while (fscanf(fp, "%d|%29[^|]|%f\n", &id, nom, &total) == 3) {
        racine = insererClient(racine, id, nom, total);
    }

    fclose(fp);
    printf("Clients charges.\n");
    return racine;
}

void sauvegarderClientsInfixe(FILE *fp, Client *racine) {
    if (!racine) return;
    sauvegarderClientsInfixe(fp, racine->gauche);
    fprintf(fp, "%d|%s|%.2f\n", racine->id, racine->nom, racine->totalDepense);
    sauvegarderClientsInfixe(fp, racine->droite);
}

void sauvegarderClientsDansFichier(Client *racine) {
    FILE *fp = fopen(CLIENTS_PATH, "w");
    if (!fp) { printf("Impossible d'ecrire %s\n", CLIENTS_PATH); return; }
    sauvegarderClientsInfixe(fp, racine);
    fclose(fp);
    printf("Clients sauvegardes.\n");
}

void libererClients(Client *racine) {
    if (!racine) return;
    libererClients(racine->gauche);
    libererClients(racine->droite);
    free(racine);
}

/* ============================
   FILE D'ATTENTE - IMPLEMENTATION
   ============================ */

void initFile(FileAttente *f) {
    f->debut = NULL;
    f->fin = NULL;
}

int fileVide(FileAttente *f) {
    return (f->debut == NULL);
}

void enfilerClient(FileAttente *f, int idClient) {
    ClientFile *n = (ClientFile*)malloc(sizeof(ClientFile));
    if (!n) { printf("Erreur malloc ClientFile.\n"); exit(EXIT_FAILURE); }
    n->idClient = idClient;
    n->suivant = NULL;

    if (!f->fin) {
        f->debut = f->fin = n;
    } else {
        f->fin->suivant = n;
        f->fin = n;
    }
}

int defilerClient(FileAttente *f) {
    if (fileVide(f)) return -1;
    ClientFile *tmp = f->debut;
    int id = tmp->idClient;

    f->debut = f->debut->suivant;
    if (!f->debut) f->fin = NULL;

    free(tmp);
    return id;
}

void afficherFile(FileAttente *f) {
    printf("\n=== File d'attente ===\n");
    if (fileVide(f)) { printf("(Vide)\n"); return; }

    for (ClientFile *c = f->debut; c != NULL; c = c->suivant) {
        printf("[%d] -> ", c->idClient);
    }
    printf("NULL\n");
}

/* ============================
   HISTORIQUE (PILE) - IMPLEMENTATION
   ============================ */

void initPile(PileTransactions *pile) {
    pile->sommet = NULL;
}

int pileVide(PileTransactions *pile) {
    return (pile->sommet == NULL);
}

void pushTransaction(PileTransactions *pile, int idClient, int idProduit, int quantite, float total) {
    Transaction *t = (Transaction*)malloc(sizeof(Transaction));
    if (!t) { printf("Erreur malloc Transaction.\n"); exit(EXIT_FAILURE); }

    t->idClient = idClient;
    t->idProduit = idProduit;
    t->quantite = quantite;
    t->total = total;

    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    strftime(t->date, sizeof(t->date), "%Y-%m-%d", tm_info);

    t->suivant = pile->sommet;
    pile->sommet = t;
}

void afficherHistorique(PileTransactions *pile) {
    printf("\n=== Historique des transactions (pile) ===\n");
    if (pileVide(pile)) { printf("(Aucune transaction)\n"); return; }

    for (Transaction *t = pile->sommet; t != NULL; t = t->suivant) {
        printf("Client:%d | Prod:%d | Qte:%d | Total:%.2f | Date:%s\n",
               t->idClient, t->idProduit, t->quantite, t->total, t->date);
    }
}

void sauvegarderHistorique(PileTransactions *pile) {
    FILE *f = fopen(HISTO_PATH, "w");
    if (!f) { printf("Impossible d'ecrire %s\n", HISTO_PATH); return; }

    for (Transaction *t = pile->sommet; t != NULL; t = t->suivant) {
        fprintf(f, "%d|%d|%d|%.2f|%s\n",
                t->idClient, t->idProduit, t->quantite, t->total, t->date);
    }
    fclose(f);
    printf("Historique sauvegarde.\n");
}

void chargerHistorique(PileTransactions *pile) {
    FILE *f = fopen(HISTO_PATH, "r");
    if (!f) return;

    int idC, idP, q;
    float tot;
    char date[20];

    while (fscanf(f, "%d|%d|%d|%f|%19[^\n]\n", &idC, &idP, &q, &tot, date) == 5) {
        Transaction *t = (Transaction*)malloc(sizeof(Transaction));
        if (!t) exit(EXIT_FAILURE);

        t->idClient = idC;
        t->idProduit = idP;
        t->quantite = q;
        t->total = tot;

        strncpy(t->date, date, sizeof(t->date) - 1);
        t->date[sizeof(t->date) - 1] = '\0';

        t->suivant = pile->sommet;
        pile->sommet = t;
    }

    fclose(f);
}

/* ============================
   TICKET
   ============================ */

void genererTicket(int idClient,
                   LignePanier panier[],
                   int nbLignes,
                   float totalFinal) {

    char path[512];
    sprintf(path, "%sticket_%d.txt", TICKETS_FOLDER, idClient);

    FILE *f = fopen(path, "w");
    if (!f) {
        printf("Impossible de creer le ticket : %s\n", path);
        return;
    }

    /* Date */
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char dateStr[20];
    strftime(dateStr, sizeof(dateStr), "%Y-%m-%d", tm_info);

    fprintf(f, "=========== TICKET DE CAISSE ===========\n");
    fprintf(f, "Client ID : %d\n", idClient);
    fprintf(f, "Date      : %s\n", dateStr);
    fprintf(f, "----------------------------------------\n");
    fprintf(f, "%-15s %5s %8s %10s\n", "Produit", "Qte", "Prix", "Total");
    fprintf(f, "----------------------------------------\n");

    for (int i = 0; i < nbLignes; i++) {
        fprintf(f, "%-15s %5d %8.2f %10.2f\n",
                panier[i].nom,
                panier[i].quantite,
                panier[i].prixUnitaire,
                panier[i].sousTotal);
    }

    fprintf(f, "----------------------------------------\n");
    fprintf(f, "TOTAL A PAYER : %.2f DH\n", totalFinal);
    fprintf(f, "========================================\n");

    fclose(f);
    printf("Ticket enregistre : %s\n", path);
}

/* ============================
   CAISSE (ANNULATION / CONFIRMATION)
   ============================ */

void passageEnCaisse(FileAttente *file,
                     Produit **listeProduits,
                     TableHachage *th,
                     Client *racineClients,
                     PileTransactions *pile) {

    if (fileVide(file)) {
        printf("Aucun client en attente.\n");
        return;
    }

    int idClient = defilerClient(file);
    Client *cl = rechercherClientParID(racineClients, idClient);
    if (!cl) {
        printf("Client %d introuvable. Annulation.\n", idClient);
        return;
    }

    printf("\n=== Passage en caisse - Client %d (%s) ===\n", cl->id, cl->nom);

    LignePanier panier[200];
    int nbLignes = 0;
    float total = 0.0f;

    while (1) {
        int idProd, q;
        printf("\nID produit (0 pour terminer le panier) : ");
        scanf("%d", &idProd);
        if (idProd == 0) break;

        printf("Quantite : ");
        scanf("%d", &q);

        if (q <= 0) {
            printf("Quantite invalide.\n");
            continue;
        }

        Produit *p = rechercherProduitParID(th, idProd);
        if (!p) {
            printf("Produit inexistant.\n");
            continue;
        }
        if (p->quantite < q) {
            printf("Stock insuffisant (stock=%d)\n", p->quantite);
            continue;
        }

        /* Décrément temporaire stock (peut être restauré si annulation) */
        p->quantite -= q;

        float sousTotal = p->prix * q;

        /* Enregistrer la ligne panier (pour ticket et annulation) */
        panier[nbLignes].idProduit = idProd;
        strcpy(panier[nbLignes].nom, p->nom);
        panier[nbLignes].quantite = q;
        panier[nbLignes].prixUnitaire = p->prix;
        panier[nbLignes].sousTotal = sousTotal;
        nbLignes++;

        total += sousTotal;

        printf("-> %s x%d = %.2f DH (stock restant %d)\n",
               p->nom, q, sousTotal, p->quantite);

        if (nbLignes >= 200) {
            printf("Panier plein (limite 200 lignes).\n");
            break;
        }
    }

    if (nbLignes == 0) {
        printf("Aucun article achete.\n");
        return;
    }

    printf("\nTOTAL = %.2f DH\n", total);

    int confirm;
    printf("Confirmer l'achat ? (1=OUI, 0=ANNULER) : ");
    scanf("%d", &confirm);

    if (confirm == 0) {
        /* ANNULATION: restaurer stock, pas de ticket, pas d'historique, pas de sauvegarde */
        for (int i = 0; i < nbLignes; i++) {
            Produit *pp = rechercherProduitParID(th, panier[i].idProduit);
            if (pp) pp->quantite += panier[i].quantite;
        }
        printf("Achat ANNULE. Stock restaure. Aucune operation sauvegardee.\n");
        return;
    }

    /* CONFIRMATION */
    cl->totalDepense += total;

    /* Historique: on enregistre seulement maintenant (achat confirmé) */
    for (int i = 0; i < nbLignes; i++) {
        pushTransaction(pile,
                        idClient,
                        panier[i].idProduit,
                        panier[i].quantite,
                        panier[i].sousTotal);
    }

    /* Ticket  */
    genererTicket(idClient, panier, nbLignes, total);

    /* Sauvegardes fichiers */
    sauvegarderProduits(*listeProduits);
    sauvegarderClientsDansFichier(racineClients);
    sauvegarderHistorique(pile);

    printf("Achat confirme et sauvegarde.\n");
}

/* ============================
   MENUS
   ============================ */

void menuProduits(Produit **listeProduits, TableHachage *th) {
    int choix;
    do {
        printf("\n=== MENU PRODUITS ===\n");
        printf("1. Afficher les produits (triee ou non)\n");
        printf("2. Ajouter un produit\n");
        printf("3. Modifier un produit\n");
        printf("4. Supprimer un produit\n");
        printf("5. Rechercher un produit (ID / NOM / ID+NOM)\n");
        printf("0. Retour\n");
        printf("Choix : ");
        scanf("%d", &choix);

        switch (choix) {
        case 1:
            afficherProduitsChoix(*listeProduits, th);
            break;
        case 2:
            ajouterProduit(listeProduits, th);
            sauvegarderProduits(*listeProduits);
            break;
        case 3:
            modifierProduit(th);
            sauvegarderProduits(*listeProduits);
            break;
        case 4:
            supprimerProduit(listeProduits, th);
            sauvegarderProduits(*listeProduits);
            break;
        case 5:
            menuRechercheProduit3Options(*listeProduits, th);
            break;
        case 0:
            break;
        default:
            printf("Choix invalide.\n");
        }
    } while (choix != 0);
}

void menuClients(Client **racineClients) {
    int choix;
    do {
        printf("\n=== MENU CLIENTS ===\n");
        printf("1. Afficher les clients (infixe)\n");
        printf("2. Ajouter un client\n");
        printf("3. Supprimer un client\n");
        printf("4. Rechercher un client par ID\n");
        printf("0. Retour\n");
        printf("Choix : ");
        scanf("%d", &choix);

        int id;
        char nom[30];
        float total;
        Client *c;

        switch (choix) {
        case 1:
            afficherClientsInfixe(*racineClients);
            break;
        case 2:
            printf("ID : "); scanf("%d", &id);
            printf("Nom : "); scanf("%29s", nom);
            printf("Total depense initial : "); scanf("%f", &total);
            *racineClients = insererClient(*racineClients, id, nom, total);
            sauvegarderClientsDansFichier(*racineClients);
            break;
        case 3:
            printf("ID du client a supprimer : "); scanf("%d", &id);
            *racineClients = supprimerClient(*racineClients, id);
            sauvegarderClientsDansFichier(*racineClients);
            break;
        case 4:
            printf("ID du client : "); scanf("%d", &id);
            c = rechercherClientParID(*racineClients, id);
            if (c) printf("Client trouve : %d | %s | Total=%.2f\n", c->id, c->nom, c->totalDepense);
            else printf("Client introuvable.\n");
            break;
        case 0:
            break;
        default:
            printf("Choix invalide.\n");
        }
    } while (choix != 0);
}

/* ============================
   MAIN
   ============================ */

int main(void) {
    Produit *listeProduits = NULL;
    TableHachage th;
    Client *racineClients = NULL;
    FileAttente file;
    PileTransactions pile;

    /* Initialisation */
    initProduits(&listeProduits, &th);
    initFile(&file);
    initPile(&pile);

    /* Chargement fichiers (si existent) */
    chargerProduits(&listeProduits, &th);
    racineClients = chargerClientsDepuisFichier();
    chargerHistorique(&pile);

    int choix;
    do {
        printf("\n==============================\n");
        printf("   MINI SUPERMARCHE - MENU   \n");
        printf("==============================\n");
        printf("1. Gestion des produits\n");
        printf("2. Gestion des clients\n");
        printf("3. Ajouter un client dans la file d'attente\n");
        printf("4. Afficher la file d'attente\n");
        printf("5. Passage en caisse (avec annulation)\n");
        printf("6. Afficher historique\n");
        printf("0. Quitter\n");
        printf("Choix : ");
        scanf("%d", &choix);

        int idClient;

        switch (choix) {
        case 1:
            menuProduits(&listeProduits, &th);
            break;
        case 2:
            menuClients(&racineClients);
            break;
        case 3:
            printf("ID du client a enfiler : ");
            scanf("%d", &idClient);
            enfilerClient(&file, idClient);
            break;
        case 4:
            afficherFile(&file);
            break;
        case 5:
            passageEnCaisse(&file, &listeProduits, &th, racineClients, &pile);
            break;
        case 6:
            afficherHistorique(&pile);
            break;
        case 0:
            printf("Au revoir !\n");
            break;
        default:
            printf("Choix invalide.\n");
        }

    } while (choix != 0);

    /* Libération mémoire clients  */
    libererClients(racineClients);

    return 0;
} 
