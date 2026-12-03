#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include<etudiant.h>
void tri_rapide(Etudiant t[],int deb,int fin){
    int pivot = partition(t,deb,fin);
    tri_rapide(t,deb,pivot-1);
    tri_rapide(t,pivot+1,fin);
}
int partition(Etudiant t[],int deb,int fin){
    int temp,i,j,pivot;
    i=deb - 1;
    pivot = t[deb].moyenne;
    for(j=deb;j<fin;j++){
        if(t[j].moyenne<pivot){
            i++;
            temp = t[j].moyenne;
            t[j].moyenne=t[i].moyenne;
            t[i].moyenne=temp;
        }
    }
    temp=pivot;
    pivot = t[i+1].moyenne;
    t[i+1].moyenne=pivot;
    return i+1;
}
void tri_insertion( Etudiant t[],int n){
    int i,j,temp;
    for(i=1;i<n;i++){
        temp=t[i].moyenne;
        j=i-1;
        while(t[j].moyenne>temp && j >=0){
            t[j+1].moyenne= t[j].moyenne;
            j++;
        }
        t[j+1].moyenne=temp;
    }    
}
int tableau_s1(Etudiant t[], int n){
    clock_t d,f;
    d=clock();
    for(int i=0;i<n;i++){
        t[i]=generer_etudiant_aleatoire();
    }
    f=clock();
    return (int)(f-d)/CLOCKS_PER_SEC;
}
int remplir_tableau_S2(Etudiant t1[],Etudiant t2[],int n){
    clock_t d,f;
    d=clock();    
    tableau_s1(t1,n);
    for(int i=0;i<n;i++){
        t2[i]=t1[i];
    }
    tri_insertion(t2,n);
    f=clock();
    return (int)(f-d)/CLOCKS_PER_SEC;
}
int afficher_tableau(Etudiant t[],int n){
    clock_t d ,f;
    d=clock();
    tri_insertion(t,n);
    for(int i=0;i<n;i++){
        printf("nom: %sprenom: %s age : %d\nsexe:%c moyenne: %.2f ", t[i].nom, t[i].prenom, t[i].age, t[i].sexe, t[i].moyenne);
    }
    f=clock();
    return (int)(f-d)/CLOCKS_PER_SEC;
}
int recherche_dichotomique(Etudiant t[],int deb,int fin,float m){
    int mid;
    int debut = deb , fin1 = fin;
    int premiere = -1,derniere =-1;
    int cpt;
    clock_t d,f;
    d=clock();
    while(deb <= fin){
        mid = (deb + fin) / 2;
        if(t[mid].moyenne == m){
            premiere = mid;
            deb = mid + 1;
        }
        else if(t[mid].moyenne < m){
            deb = mid + 1;
        }
        else{
            fin = mid - 1;
        }
    }
    while(deb <= fin){
        mid = (deb + fin) / 2;
        if(t[mid].moyenne == m){
            derniere = mid;
            fin = mid - 1;
        }
        else if(t[mid].moyenne < m){
            deb = mid + 1;
        }
        else{
            fin = mid - 1;
        }
    }

    if(premiere == -1){
        printf("la moyenne demandé n'existe pas");
    }else{
        cpt = derniere - premiere +1;
        printf("la moyenne demandé existe et elle apparait : %d" ,cpt);
    }
    f=clock();
    return (int)(f-d)/CLOCKS_PER_SEC;
}
int recherche_sequentielle(Etudiant t[],int n,float m){
    int cpt;
    int i;
    clock_t d,f;
    d = clock();
    cpt = 0;
    for(i=0;i<n;i++){
        if(t[i].moyenne=m){
            cpt++;
        }
    }
    if(cpt == 0){
        printf("la moyenne demandé n'existe pas");

    }else{
        printf("la moyenne demandé existe et elle apparait : %d" ,cpt);
    }
    f=clock();
    return (int)(f-d)/CLOCKS_PER_SEC;
}
int supprimer_etudiant(Etudiant t[],int n,Etudiant e){
    int i,j;
    clock_t d,f;
    d=clock();
    for(i=0;i<n;i++){
        if(egal_etudiant(&t[i],&e)){
            for(j=n;j>=i;j--){
                t[j-1]=t[j];
            }
        }
        n--;
        i--;
    }
    f=clock();
    return (int)(f-d)/CLOCKS_PER_SEC;
}
int keme_etudiant(Etudiant t[],int n,int k){
    clock_t d,f;
    d=clock();
    tri_rapide(t,0,n-1);
    printf("le %d eme etudiant est : %s %s %d %.2f",n-k+1,t[n-k].nom,t[n-k].prenom,t[n-k].age,t[n-k].moyenne);
    f=clock();
    return (int)(f-d)/CLOCKS_PER_SEC;
}
int keme_etudiant_trié(Etudiant t[],int n,int k){
    clock_t d,f;
    d=clock();
    printf("le %d eme etudiant est : %s %s %d %.2f",n-k+1,t[n-k].nom,t[n-k].prenom,t[n-k].age,t[n-k].moyenne);
    f=clock();
    return (int)(f-d)/CLOCKS_PER_SEC;
}