#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include"listes_chainees.h"
T_List creer_maillon(Etudiant e){
    T_List p;
    p=malloc(sizeof(T_Node));
    if(p==NULL){
        return NULL;
    }
    p->value=e;
    p->next=NULL;
    return p;
}
T_List ajouter_tete(T_List l,Etudiant e){
    T_List p;
    p=creer_maillon(e);
    if(p==NULL){
        return l;
    }
    p->next=l;
    return p;
}
T_List ajouter_fin(T_List l,Etudiant e){
    T_List p,q;
    p=creer_maillon(e);
    if(p==NULL){
        return l;
    }
    if(l==NULL){
        return p;
    }
    q=l;
    while(q->next!=NULL){
        q=q->next;
    }
    q->next=p;
    return l;
}
int longueur_liste(T_List l){
    int n=0;
    while(l!=NULL){
        n++;
        l=l->next;
    }
    return n;
}
void detruire_liste(T_List l){
    T_List p;
    while(l!=NULL){
        p=l->next;
        free(l);
        l=p;
    }
}
T_List tri_rapide_liste(T_List l){
    T_List inf,sup,piv,p,q;
    if(l==NULL || l->next==NULL){
        return l;
    }
    inf=NULL;
    sup=NULL;
    piv=l; //le pivot est le premier maillon
    p=l->next;
    while(p!=NULL){
        q=p;
        p=p->next;
        if(q->value.moyenne<piv->value.moyenne){
            q->next=inf;
            inf=q;
        }else{
            q->next=sup;
            sup=q;
        }
    }
    inf=tri_rapide_liste(inf);
    sup=tri_rapide_liste(sup);
    piv->next=sup;
    if(inf==NULL){
        return piv;
    }
    q=inf;
    while(q->next!=NULL){
        q=q->next;
    }
    q->next=piv; //inf + pivot + sup
    return inf;
}
T_List tri_insertion_liste(T_List l){
    T_List s,p,q;
    s=NULL; //liste triee
    while(l!=NULL){
        p=l;
        l=l->next;
        if(s==NULL || p->value.moyenne<s->value.moyenne){
            p->next=s;
            s=p;
        }else{
            q=s;
            while(q->next!=NULL && q->next->value.moyenne<=p->value.moyenne){
                q=q->next;
            }
            p->next=q->next;
            q->next=p;
        }
    }
    return s;
}
double remplir_liste(T_List *l,int n){
    clock_t d,f;
    detruire_liste(*l);
    *l=NULL;
    d=clock();
    for(int i=0;i<n;i++){
        *l=ajouter_tete(*l,generer_etudiant_aleatoire()); //remplissage aleatoire d'etudiants
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
double afficher_liste(T_List l){
    clock_t d ,f;
    d=clock();
    while(l!=NULL){
        printf("nom: %s prenom: %s age : %d\nsexe:%c moyenne: %.2f \n", l->value.nom, l->value.prenom, l->value.age, l->value.sexe, l->value.moyenne);
        l=l->next;
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
double recherche_sequentielle_liste(T_List l,float m){
    int cpt;
    clock_t d,f;
    d = clock();
    cpt = 0;
    while(l!=NULL){
        if(comparer_moyenne(l->value.moyenne,m)==0){
            cpt++;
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
double supprimer_etudiant_liste(T_List *l,Etudiant e){
    T_List *pp,p;
    clock_t d,f;
    d=clock();
    pp=l;
    while(*pp!=NULL){
        if(egal_etudiant(&(*pp)->value,&e)){
            p=*pp;
            *pp=p->next;
            free(p);
        }else{
            pp=&(*pp)->next;
        }
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
double keme_etudiant_liste(T_List *l,int k){
    int n,i;
    T_List p;
    clock_t d,f;
    d=clock();
    n=longueur_liste(*l);
    if(k<1 || k>n){
        printf("k invalide");
    }else{
        *l=tri_rapide_liste(*l);
        p=*l;
        for(i=0;i<n-k;i++){
            p=p->next;
        }
        printf("le %d eme etudiant est : %s %s %d %.2f",k,p->value.nom,p->value.prenom,p->value.age,p->value.moyenne);
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
