#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include"listes_chainees.h"
//cree un maillon isole contenant l'etudiant e
T_List creer_maillon(Etudiant e){
    T_List p;
    p=malloc(sizeof(T_Node)); //reserve la memoire du maillon
    if(p==NULL){
        return NULL; //echec de l'allocation
    }
    p->value=e; //copie l'etudiant dans le maillon
    p->next=NULL; //pas de suivant pour l'instant
    return p;
}
//ajoute un etudiant au debut de la liste en o(1)
T_List ajouter_tete(T_List l,Etudiant e){
    T_List p;
    p=creer_maillon(e);
    if(p==NULL){
        return l; //liste inchangee si l'allocation echoue
    }
    p->next=l; //le nouveau maillon pointe vers l'ancienne tete
    return p; //le nouveau maillon devient la tete
}
//ajoute un etudiant a la fin de la liste en o(n)
T_List ajouter_fin(T_List l,Etudiant e){
    T_List p,q;
    p=creer_maillon(e);
    if(p==NULL){
        return l;
    }
    if(l==NULL){
        return p; //liste vide donc le nouveau maillon est la tete
    }
    q=l;
    while(q->next!=NULL){ //on cherche le dernier maillon
        q=q->next;
    }
    q->next=p; //on accroche le nouveau maillon a la fin
    return l;
}
//compte le nombre de maillons de la liste
int longueur_liste(T_List l){
    int n=0;
    while(l!=NULL){ //parcours jusqu'a la fin
        n++;
        l=l->next;
    }
    return n;
}
//libere tous les maillons de la liste
void detruire_liste(T_List l){
    T_List p;
    while(l!=NULL){
        p=l->next; //on garde le suivant avant de liberer
        free(l);
        l=p;
    }
}
//tri rapide recursif sur la liste avec le premier maillon comme pivot
T_List tri_rapide_liste(T_List l){
    T_List inf,sup,piv,p,q;
    if(l==NULL || l->next==NULL){
        return l; //cas d'arret : liste vide ou un seul maillon
    }
    inf=NULL; //maillons plus petits que le pivot
    sup=NULL; //maillons plus grands ou egaux au pivot
    piv=l; //le pivot est le premier maillon
    p=l->next;
    while(p!=NULL){ //partition de la liste en deux
        q=p;
        p=p->next;
        if(q->value.moyenne<piv->value.moyenne){
            q->next=inf; //q va dans la liste inf
            inf=q;
        }else{
            q->next=sup; //q va dans la liste sup
            sup=q;
        }
    }
    inf=tri_rapide_liste(inf); //tri recursif de la partie inf
    sup=tri_rapide_liste(sup); //tri recursif de la partie sup
    piv->next=sup; //le pivot est place avant sup
    if(inf==NULL){
        return piv;
    }
    q=inf;
    while(q->next!=NULL){ //on cherche la fin de inf
        q=q->next;
    }
    q->next=piv; //inf + pivot + sup
    return inf;
}
//tri par insertion sur la liste : on construit une liste triee s
T_List tri_insertion_liste(T_List l){
    T_List s,p,q;
    s=NULL; //liste triee
    while(l!=NULL){
        p=l; //maillon a inserer
        l=l->next;
        if(s==NULL || p->value.moyenne<s->value.moyenne){
            p->next=s; //insertion en tete de s
            s=p;
        }else{
            q=s;
            while(q->next!=NULL && q->next->value.moyenne<=p->value.moyenne){
                q=q->next; //on avance jusqu'a la bonne place
            }
            p->next=q->next; //insertion apres q
            q->next=p;
        }
    }
    return s;
}
//vide la liste puis la remplit avec n etudiants aleatoires et renvoie le temps en secondes
double remplir_liste(T_List *l,int n){
    clock_t d,f;
    detruire_liste(*l); //on libere l'ancienne liste
    *l=NULL;
    d=clock(); //debut du chronometre
    for(int i=0;i<n;i++){
        *l=ajouter_tete(*l,generer_etudiant_aleatoire()); //remplissage aleatoire d'etudiants
    }
    f=clock(); //fin du chronometre
    return (double)(f-d)/CLOCKS_PER_SEC;
}
//affiche tous les etudiants de la liste et renvoie le temps en secondes
double afficher_liste(T_List l){
    clock_t d ,f;
    d=clock();
    while(l!=NULL){ //on parcourt chaque maillon
        printf("nom: %s prenom: %s age : %d\nsexe:%c moyenne: %.2f \n", l->value.nom, l->value.prenom, l->value.age, l->value.sexe, l->value.moyenne);
        l=l->next;
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
//cherche une moyenne m et compte ses occurrences dans la liste
double recherche_sequentielle_liste(T_List l,float m){
    int cpt;
    clock_t d,f;
    d = clock();
    cpt = 0; //nombre d'occurrences trouvees
    while(l!=NULL){
        if(comparer_moyenne(l->value.moyenne,m)==0){
            cpt++; //une occurrence de plus
        }
        l=l->next;
    }
    if(cpt == 0){
        printf("la moyenne demandé n'existe pas");
    }else{
        printf("la moyenne demandé existe et elle apparait : %d" ,cpt);
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
//supprime de la liste tous les maillons egaux a l'etudiant e
double supprimer_etudiant_liste(T_List *l,Etudiant e){
    T_List *pp,p;
    clock_t d,f;
    d=clock();
    pp=l; //pp pointe sur le pointeur du maillon courant
    while(*pp!=NULL){
        if(egal_etudiant(&(*pp)->value,&e)){
            p=*pp; //maillon a supprimer
            *pp=p->next; //on contourne le maillon
            free(p);
        }else{
            pp=&(*pp)->next; //on passe au maillon suivant
        }
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
//affiche le k eme meilleur etudiant apres tri croissant de la liste
double keme_etudiant_liste(T_List *l,int k){
    int n,i;
    T_List p;
    clock_t d,f;
    d=clock();
    n=longueur_liste(*l);
    if(k<1 || k>n){
        printf("k invalide");
    }else{
        *l=tri_rapide_liste(*l); //tri croissant par moyenne
        p=*l;
        for(i=0;i<n-k;i++){ //on avance jusqu'au k eme en partant de la fin
            p=p->next;
        }
        printf("le %d eme etudiant est : %s %s %d %.2f",k,p->value.nom,p->value.prenom,p->value.age,p->value.moyenne);
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
