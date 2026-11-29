public class Student{
    public static void main(String[]args){
        Student_Info Malik=new Student_Info("Malik", 18, 3.5, 0.5);
        Student_Info Haman=new Student_Info("Haman", 12.5, 13, 11);
        Student_Info Ilyes=new Student_Info("Ilyes", 14.5, 16, 18);
        Malik.moyenne_calc();
        Haman.moyenne_calc();
        Ilyes.moyenne_calc();
        Malik.afficher_moyenne();
        Haman.afficher_moyenne();
        Ilyes.afficher_moyenne();
    }
}