#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include"etudiant.h"
// FONCTIONS DE TRI
int partition(Etudiant t[],int deb,int fin){
    int i,j;
    Etudiant temp;
    float pivot;
    i=deb - 1;
    pivot = t[fin].moyenne;
    for(j=deb;j<fin;j++){
        if(t[j].moyenne<pivot){
            i++;
            temp = t[j];
            t[j] = t[i];
            t[i] = temp;
        }
    }
    temp = t[fin];
    t[fin] = t[i+1];
    t[i+1] = temp;
    return i+1;
}
void tri_rapide(Etudiant t[],int deb,int fin){
    if (deb < fin){
        int pivot = partition(t,deb,fin);
        tri_rapide(t,deb,pivot-1);
        tri_rapide(t,pivot+1,fin);
    }
}
void tri_insertion( Etudiant t[],int n){
    int i,j;
    Etudiant temp;
    for(i=1;i<n;i++){
        temp=t[i];
        j=i-1;
        while(j >=0 && t[j].moyenne>temp.moyenne){
            t[j+1]= t[j];
            j--;
        }
        t[j+1]=temp;
    }    
}
// REMPLISSAGE DE TABLEAUX
double tableau_s1(Etudiant t[], int n){
    clock_t d,f;
    d=clock();
    for(int i=0;i<n;i++){
        t[i]=generer_etudiant_aleatoire(); //remplissage aleatoire d'etudiants
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
double tableau_S2_tri(Etudiant t1[],Etudiant t2[],int n){
    clock_t d,f;
    d=clock();    
    tableau_s1(t1,n);
    for(int i=0;i<n;i++){
        t2[i]=t1[i];
    }
    tri_insertion(t2,n);
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
//AFFICHAGE DES TABLEAUX
double afficher_tableau(Etudiant t[],int n){
    clock_t d ,f;
    d=clock();
    for(int i=0;i<n;i++){
        printf("nom: %s prenom: %s age : %d\nsexe:%c moyenne: %.2f \n", t[i].nom, t[i].prenom, t[i].age, t[i].sexe, t[i].moyenne);
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
// FONCTIONS DE RECHERCHE
double recherche_dichotomique(Etudiant t[],int deb,int fin,float m){
    int mid;
    int debut = deb , fin1 = fin;
    int premiere = -1,derniere =-1;
    int cpt;
    clock_t d,f;
    d=clock();
    while (deb <= fin) {
        mid = deb + (fin - deb) / 2;
        if (t[mid].moyenne == m) {
            premiere = mid;
            fin = mid - 1;         
        } else if (t[mid].moyenne < m) {
            deb = mid + 1;
        } else {
            fin = mid - 1;
        }
    }
    if (premiere != -1) {
        deb = premiere;
        fin = fin1;               
        while (deb <= fin) {
            mid = deb + (fin - deb) / 2;
            if (t[mid].moyenne == m) {
                derniere = mid;
                deb = mid + 1;      /* on continue à droite */
            } else if (t[mid].moyenne < m) {
                deb = mid + 1;
            } else {
                fin = mid - 1;
            }
        }
    }
    if(premiere == -1){
        printf("la moyenne demandé n'existe pas");
    }else{
        cpt = derniere - premiere +1;
        printf("la moyenne demandé existe et elle apparait : %d" ,cpt);
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
double recherche_sequentielle(Etudiant t[],int n,float m){
    int cpt;
    int i;
    clock_t d,f;
    d = clock();
    cpt = 0;
    for(i=0;i<n;i++){
        if(t[i].moyenne==m){
            cpt++;
        }
    }
    if(cpt == 0){
        printf("la moyenne demandé n'existe pas");

    }else{
        printf("la moyenne demandé existe et elle apparait : %d" ,cpt);
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
// FONCTION DE SUPPRESSION
double supprimer_etudiant(Etudiant t[],int *n,Etudiant e){
    int i,j;
    clock_t d,f;
    d=clock();
    j = 0;
    for(i=0;i<*n;i++){
        if(!egal_etudiant(&t[i],&e)){
            t[j]=t[i];
            j++;
        }
    }
    *n = j;
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
// FONCTION DE RECHERCHE DU K-EME ETUDIANT
double keme_etudiant(Etudiant t[],int n,int k){
    clock_t d,f;
    d=clock();
    tri_rapide(t,0,n-1);
    for (int i = n ; i>=n-k;i--){
    printf("le %d eme etudiant est : %s %s %d %.2f",i,t[i].nom,t[i].prenom,t[i].age,t[i].moyenne);
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}
double keme_etudiant_tri(Etudiant t[],int n,int k){
    clock_t d,f;
    d=clock();
    for (int i = n ; i>=n-k;i--){
    printf("le %d eme etudiant est : %s %s %d %.2f",i,t[i].nom,t[i].prenom,t[i].age,t[i].moyenne);
    }
    f=clock();
    return (double)(f-d)/CLOCKS_PER_SEC;
}