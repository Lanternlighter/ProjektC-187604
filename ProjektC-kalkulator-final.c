#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
//deklaracja zmiennych
#define LIMIT 100 //max rozmiar tablic
typedef struct {
    double Wartosc; //wartosc po operacji
    char Operacja[32]; //tekst operacji, ktora ja wywolala
} Wpis_Historii;
char Tekst[256]; //tu trafia input użytkownika
char *Miejsce; //pointer do analizy inputu
double Wynik;   //aktualna liczba
char Zmienne_Nazwy[LIMIT][32]; //nazwy zapisanych zmiennych
double Zmienne_Wartosci[LIMIT]; //wartości powyższych zmiennych
int Zmienne_Ile; //ile zmiennych jest zapisanych
Wpis_Historii Historia[LIMIT]; //pary {wartosc, operacja} dla kazdego kroku
int Historia_Ile; //ile wpisów jest w historii
int Blad; //zeruje błąd

void Ekran(char *Liczba) //funkcja pokazująca interfejs, tzn aktualną liczbę oraz dostępne komendy
{
    printf("\033[2J\033[H"); //jedyny sposób jaki znalazłem żeby wyczyścić ekran
    if (Liczba[0] == '\0') // pokaż zero lub liczbe jeśli istnieje
        printf(": 0\n");
    else
        printf(": %s\n", Liczba);
    printf("\n----------------------------------------\n");
    printf("/power1 ()           Potegowanie do () podstawy liczby\n");
    printf("/power2 ()           Potegowanie do liczby podstawy ()\n");
    printf("/log1 ()             Logarytm z liczby o podstawie ()\n");
    printf("/log2 ()             Logarytm () o podstawie liczby\n");
    printf("/sin                 Sinus\n");
    printf("/cos                 Cosinus\n");
    printf("/tan                 Tangens\n");
    printf("/sqrt                Pierwiastek\n");
    printf("/abs                 Wartosc bezwzgledna\n");
    printf("/save ()             Zapisz liczbe pod zmienna (jedno slowo)\n");
    printf("/unset ()            Wyczysc wskazana zmienna\n");
    printf("/undo                Cofnij ostatnia zmiane\n");
    printf("/history             Pokaz historie\n");
    printf("/savefile ().txt     Zapisz historie (nazwa.txt)\n");
    printf("/loadfile ().txt     Wczytaj historie\n");
    printf("/savecsv ().csv      Zapisz historie do CSV (nazwa.csv)\n");
    printf("/loadcsv ().csv      Wczytaj historie z CSV\n");
    printf("/reset               Wyzeruj\n");
    printf("/quit                Zakoncz program\n");
    printf("----------------------------------------\n>");
    fflush(stdout);
}
void Historia_Zapisz(char *Operacja) //dopisuje {wynik, operacja}, czyści jak się przepełni
{
    if (Historia_Ile==LIMIT) { //wyrzuca najstarszy wpis żeby zrobic miejsce
        for (int i=1; i<LIMIT; i+=1) Historia[i-1]=Historia[i];
        Historia_Ile=LIMIT-1;
    }
    Historia[Historia_Ile].Wartosc=Wynik; //wartosc po operacji
    strncpy(Historia[Historia_Ile].Operacja, Operacja, 31); //sam tekst wejscia
    Historia[Historia_Ile].Operacja[31]='\0'; //żeby strcmp/printf widziały koniec
    Historia_Ile+=1;
}
int Zmienne_Znajdz(char *Nazwa) //wyszukuje indeks zapisanej zmiennej
{
    for (int i=0; i<Zmienne_Ile; i+=1)
        if (!strcmp(Zmienne_Nazwy[i], Nazwa)) { //nazwa zgadza sie z tablica, trzeba zanegowac bo strcomp zwraca wtedy 0
            return i; //zwraca indeks
        }
    return -1; //nie znaleziono
}
double Wyrazenie(void);
double Czynnik(void) //analiza inputu użytkownika. Sprawdza, czy podane wejście jest właściwe oraz co ma ono znaczyć, idąc symbol po symbolu za pomocą znacznika miejsce
{
    if (*Miejsce=='+') {
        Miejsce+=1;
        return Czynnik(); //zostawia wartosc pozytywna
    }
    if (*Miejsce=='-') {
        Miejsce+=1;
        return -Czynnik(); //neguje wartosc
    }
    if (*Miejsce=='(') {
        Miejsce+=1;
        double x=Wyrazenie(); //zapisuje wnetrze nawiasu
        if (*Miejsce==')') {Miejsce++;} //czy nawias jest zamkniety
        else Blad=1; //jak nie to błąd
        return x; //zwraca zawartosc nawiasu
    }
    if (isdigit((unsigned char)*Miejsce) || *Miejsce=='.') { //znaleziono liczbę
        char *Koniec; //gdzie liczba się ma się kończyć
        double x=strtod(Miejsce, &Koniec); //zamienia od początku do końca liczbę na double
        Miejsce=Koniec; //przesunięcie znacznika
        return x;
    }
    if (isalpha((unsigned char)*Miejsce)) { //jak wystąpi znak
        char Ciag_Znakow[32]; //miejsce do zapisania ciągu znaków
        int i=0;
        while (isalpha((unsigned char)*Miejsce)) { //j.w.
            if (i<31) {Ciag_Znakow[i++]=*Miejsce;}
            Miejsce++;
        }
        Ciag_Znakow[i]='\0'; //żeby strcmp widział koniec ciągu
        if (*Miejsce=='(') {
            Miejsce++;
            double x= Wyrazenie();
            if (*Miejsce==')') {Miejsce++;} //j.w.
            else Blad=1; //j.w.
            //użycie działań na wyrażeniu x
            if (!strcmp(Ciag_Znakow, "sin")) {return sin(x);}
            if (!strcmp(Ciag_Znakow, "cos")) {return cos(x);}
            if (!strcmp(Ciag_Znakow, "tan")) {return tan(x);}
            if (!strcmp(Ciag_Znakow, "sqrt")) {return sqrt(x);}
            if (!strcmp(Ciag_Znakow, "log")) {return log(x);}
            if (!strcmp(Ciag_Znakow, "abs")) {return fabs(x);}
            Blad = 1; //jeśli poprzednie sprawdzenia nie zwróciły return
            return 0;
        }
        int Zmienna_i=Zmienne_Znajdz(Ciag_Znakow); //jak nie wyżej, to może zmienna
        if (Zmienna_i>=0) {return Zmienne_Wartosci[Zmienna_i];} //szuka indeksu po nazwie, a potem zwraca wartość po indeksie
    }
    Blad = 1; //na wszelki wypadek
    return 0;
}
double Potega(void) //funkcja do potęgowania wewnątrz wyrażenia (np. +2(3^4)
{
    double x=Czynnik();
    if (*Miejsce=='^') { //sprawdza czy występuje znak ^, jeżeli tak, to potęguje
        Miejsce++;
        x=pow(x, Potega()); //za pomocą rekursywnego odniesienia potęguje do następnej podanej liczby
    }
    return x;
}
double Iloczyn(void) //ta funkcja między potęgowaniem a dodawaniem
{
    double x=Potega(); //odwołuje się do potęgi aby utrzymać kolejność operacji
    while (!Blad) { //jeśli wystąpił błąd to ignorować następne instrukcje
        if (*Miejsce=='*') { // sprawdza czy jest to mnożenie
            Miejsce++;
            x*=Potega(); //poprawna kolejność
        } else if (*Miejsce=='/') { //sprawdza czy jest to dzielenie
            Miejsce++;
            double y=Potega();//j.w. co do drugiej części
            if (y==0) Blad = 1; //niemożliwe dzielenie przez zero
            else x/=y;
        } else if (isdigit((unsigned char)*Miejsce) || //ta część służy do mnożenia bez znaku *, np. w przypadku 2x (2*x)
                   isalpha((unsigned char)*Miejsce) || //lub liczb dziesiętnych jak 2.5, lub nawiasów jak 2(3)
                   *Miejsce=='('||*Miejsce == '.') {
            x*=Potega(); //j.w.
        } else break;
    }
    return x;
}
double Wyrazenie(void) //Najniższa warstwa obsługująca dodawanie i odejmowanie
{
    double x=Iloczyn(); //odnosi się do iloczynu żeby utrzymać kolejność operacji
    while (!Blad) {
        if (*Miejsce=='+') { //przypadek dodawania
            Miejsce++;
            x+=Iloczyn();
        } else if (*Miejsce == '-') { //przypadek odejmowania
            Miejsce++;
            x-=Iloczyn();
        } else break;
    }
    return x;
}
double Oblicz(char *Wejscie) //funkcja sprawdza wielkość inputu i zeruje znacznik i błąd
{
    if (strlen(Wejscie)>=sizeof(Tekst)) { //jeżeli input jest większy niż dozwolony, błąd
        Blad = 1;
        return 0;
    }
    strcpy(Tekst, Wejscie); //w innym przypadku, input jest zaakceptowany
    Miejsce=Tekst; //zeruje znacznik
    Blad=0; //zeruje błąd
    double x=Wyrazenie(); //przerzuca do funkcji analizującej input
    while (isspace((unsigned char)*Miejsce)) Miejsce+=1; //końcowe spacje nie są błędem
    if (*Miejsce) Blad=1; //zostało coś nieprzetworzonego, np. "2)"
    return x;
}
int Czy_Tylko_Cyfry(char *Znak) //sprawdza czy wpis użytkownika składa się wyłącznie z cyfr
{
    if (!*Znak) return 0; //pusty input nie jest liczbą
    while (*Znak)
        if (!isdigit((unsigned char)*Znak++)) {return 0;} //jeśli wykryto inny znak, zwraca 0
    return 1;
}
int Zmienna_Pop_Nazwa(char *Znak) //sprawdza czy wpis użytkownika składa się wyłącznie z liter (dla zapisu zmiennych)
{
    if (!isalpha((unsigned char)*Znak)) {return 0;} //jak nie jest znakiem, wyjdź. if a potem pętla żeby nie zezwalać pustych ciągów
    for (Znak+=1; *Znak; Znak++)
        if (!isalpha((unsigned char)*Znak)) {return 0;}
    return 1;
}
int Pobierz_Argument(char *Linia, char *Komenda, double *Argument) // sprawdza czy input ma strukturę "/komenda argument"
{
    int Dlugosc=strlen(Komenda); //przechowuje liczbowy rozmiar komendy
    if (strncmp(Linia, Komenda, Dlugosc)||Linia[Dlugosc]!=' ' || !Linia[Dlugosc+1]) { //jeśli początek linii jest równy komendzie (strcmp zwraca 0 co pomija if), po komendzie nie ma spacji lub znaleziono dodatkowe znaki, pomiń
        return 0;
    }
    *Argument = Oblicz(Linia+Dlugosc+1); //ustawia wskaźnik po komendzie i daje liczby do funkcji oblicz
    return !Blad; //jak nie ma błędu to git, jak jest to nie
}
int Plikowanie(char *Linia) //obsługuje /savefile, /loadfile, /savecsv i /loadcsv
{
    char Nazwa_Pliku[67]; //zmienna na nazwe pliku
    char Linia_Pliku[256]; //jedna linia wczytana z pliku
    double Wpis; //krzesło na odczytana linie
    char Operacja[32]; //krzesło na odczytana operacje
    if (!strncmp(Linia, "/savefile ", 10) || !strncmp(Linia, "/savecsv ", 9)) { //część obsługująca zapis pliku
        int Csv = Linia[8]=='s'; //"/savecsv " ma 's' na indeksie 8, "/savefile " ma tam 'i'
        if (sscanf(Linia+(Csv?9:10), "%66s", Nazwa_Pliku)!=1) {return 1;} //zczytuje wszystko co następuje po komendzie jako nazwe
        FILE *Plik=fopen(Nazwa_Pliku, "w"); //pointer do pliku do zapisu
        if (!Plik) {return 1;} //gdyby nie było dostępu
        if (Csv) fprintf(Plik, "wartosc,operacja\n"); //naglowek tylko w CSV
        for (int i=0; i<Historia_Ile; i++) { //przepisuje wartość z historii do pliku linia po linii
            if (!Csv) {fprintf(Plik, "%.10g\n", Historia[i].Wartosc); continue;}
            strcpy(Operacja, Historia[i].Operacja);
            for (char *p=Operacja; *p; p+=1) //przecinek zepsułby format
                if (*p==',') *p=' ';
            fprintf(Plik, "%.10g,%s\n", Historia[i].Wartosc, Operacja);
        }
        fclose(Plik); //koniec zapisu
        return 1;
    }
    if (!strncmp(Linia, "/loadfile ", 10) || !strncmp(Linia, "/loadcsv ", 9)) { //część obsługująca wczytywanie pliku
        int Csv = Linia[8]=='s'; //j.w.
        if (sscanf(Linia+(Csv?9:10), "%66s", Nazwa_Pliku)!=1) {return 1;} //j.w.
        FILE *plik = fopen(Nazwa_Pliku, "r"); //j.w.
        if (!plik) {return 1;}
        Historia_Ile=0; //zeruje aktualną historię działań
        if (Csv) { //naglowek po prostu nie pasuje do formatu "%lf,%s" i jest pomijany
            while (fgets(Linia_Pliku, sizeof(Linia_Pliku), plik))
                if (sscanf(Linia_Pliku, "%lf,%31[^\n\r]", &Wpis, Operacja)==2 && Historia_Ile<LIMIT) {
                    Historia[Historia_Ile].Wartosc=Wpis;
                    strcpy(Historia[Historia_Ile].Operacja, Operacja);
                    Historia_Ile+=1;
                }
        } else {
            while (fscanf(plik, "%lf", &Wpis)==1 && Historia_Ile<LIMIT) {
                Historia[Historia_Ile].Wartosc=Wpis;
                Historia[Historia_Ile].Operacja[0]='\0'; //stare pliki nie maja operacji
                Historia_Ile+=1;
            }
        }
        fclose(plik); //j.w.
        return 1;
    }
    return 0;
}
int main(void) //GENESIS
{
    char Linia[256]="";
    char Liczba[256]="";
    while (1==1) { //ciągła pętla
        Ekran(Liczba); //wczytuje interfejs pokazując aktualną liczbę
        if (!fgets(Linia, sizeof(Linia), stdin)) {break;} //pobiera input (fgets bo scanf sie psuje ze spacjami), negacja bo jak się nie powiedzie to będzie 1 i wtedy wychodzi
        Linia[strcspn(Linia, "\n")] = '\0'; //fgets zostawia na końcu newline który psuje potem formatowanie, więc jest zastąpiony oznaczeniem końca
        if (!strcmp(Linia, "/quit")) break; //jak /quit to wychodzi z programu. negacja bo strcmp zwraca 0 jak się zgadza
        if (Czy_Tylko_Cyfry(Linia)) { //przypadek w którym użytkownik wpisze tylko liczby, wtedy są one doklejona na koniec aktualnej liczby
            if (strlen(Liczba)+strlen(Linia)<sizeof(Liczba)) { //sprawdza czy nie będzie za duża
                if (!*Liczba) {strcpy(Liczba, Linia);} //jak wynik był równy 0 tzn pusty to po prostu kopiuje wartość podaną do niego
                else {strcat(Liczba, Linia);} // w innym przypadku dokleja go na koniec
                Wynik=atof(Liczba); //ascii to floating point tzn zamienia z tekstu na liczbe i tak powstaje wynik
                Historia_Zapisz(Linia); //wpis: wynik po doklejeniu i wpisane cyfry
            }
            continue;
        }
        if (!strcmp(Linia, "/undo")) { //cofnięcie ostatniego działania
            if (Historia_Ile) { //jak cokolwiek jest w historii
                Historia_Ile-=1; //usuwa ostatni wpis
                Wynik = Historia_Ile ? Historia[Historia_Ile-1].Wartosc : 0; //wraca do poprzedniego wyniku
                snprintf(Liczba, sizeof(Liczba), "%.10g", Wynik); //zamienia wynik na string (liczba) ktory jest potrzebny w tym formacie do doklejania liczb i wyswietlenia w funkcji ekran
            }
            continue;
        }
        if (!strcmp(Linia, "/reset")) { //szybko zeruje aktualną liczbę
            Wynik=0; //zerowanie
            Liczba[0] = '\0'; //poprawia znak końca
            Historia_Zapisz(Linia); //wpis: 0 i komenda /reset
            continue;
        }
        if (!strcmp(Linia, "/history")) { //pokazuje wartosci i operacje z historii, drukuje sie wlasnie, bo po nim Ekran i tak przerysowuje ekran
            for (int i=0; i<Historia_Ile; i+=1)
                printf("%3d. %-14g %s\n", i+1, Historia[i].Wartosc, Historia[i].Operacja);
            continue;
        }
        if (Plikowanie(Linia)) {continue;} //komendy dot. plików: /savefile, /loadfile, /savecsv, /loadcsv, jak nie pasuja to zwraca 0 i idzie dalej
        double Wynik_Backup=Wynik; //tymczasowa kopia wyniku do sprawdzania
        double Argument; //dla komend które potrzebują dodatkowego argumentu np. /power1
        //tutaj są sprawdzane komendy użyte przez użytkownika które działają bezpośrednio na aktualny wynik
        if (!strcmp(Linia, "/sin")) {Wynik_Backup=sin(Wynik);} //dla sinusa
        else if (!strcmp(Linia, "/cos")) {Wynik_Backup=cos(Wynik);} // dla cosinusa
        else if (!strcmp(Linia, "/tan")) {Wynik_Backup=tan(Wynik);}//dla tangensa
        else if (!strcmp(Linia, "/sqrt")) { //pierwiastkowanie
            if (Wynik<0) {continue;} //nie pierwiastkuj liczby ujemnej, już mam dość liczb zespolonych
            Wynik_Backup=sqrt(Wynik);
        }
        else if (!strcmp(Linia, "/abs")) {Wynik_Backup=fabs(Wynik);} //wartość bezwzględna
        else {Wynik_Backup=NAN;} //w innym przypadku zneutralizować gagatka
        if (isfinite(Wynik_Backup)) { //jak jest skończoną liczbą do dalej
            Historia_Zapisz(Linia); //zapis w historii
            Wynik = Wynik_Backup; //scalamy wynik z tymczasową wartością po przejściu prób
            snprintf(Liczba, sizeof(Liczba), "%.10g", Wynik); //j.w. aktualizuje liczbę
            continue;
        }
        if (Pobierz_Argument(Linia, "/power1", &Argument)) //dla potęgowania liczby do potęgi argumentu
            Wynik_Backup=pow(Wynik, Argument);
        else if (Pobierz_Argument(Linia, "/power2", &Argument)) //dla potęgowanie argumentu do potęgi liczby
            Wynik_Backup=pow(Argument, Wynik);
        else if (Pobierz_Argument(Linia, "/log1", &Argument)) { //logarytm liczby o podstawie argumentu
            if (Wynik<=0 || Argument<=0 || Argument==1) {continue;}
            Wynik_Backup=log(Wynik)/log(Argument);
        }
        else if (Pobierz_Argument(Linia, "/log2", &Argument)) { //logarytm argumentu o podstawie liczby
            if (Argument<=0 || Wynik<=0 || Wynik==1) {continue;}
            Wynik_Backup=log(Argument)/log(Wynik);
        }
        else {Wynik_Backup=NAN;} //j.w.
        if (isfinite(Wynik_Backup)) { //jw.
            Historia_Zapisz(Linia); //j.w.
            Wynik=Wynik_Backup; //j.w.
            snprintf(Liczba, sizeof(Liczba), "%.10g", Wynik); //j.w.
            continue;
        }
        if (!strncmp(Linia, "/save ", 6)) { //obsługa zapisu liczby do zmiennej
            char Nazwa[32], Nadmiar;
            if (sscanf(Linia+6, "%31s %c", Nazwa, &Nadmiar)!= 1 || //jak wystąpiła zbyt długa nazwa lub
                !Zmienna_Pop_Nazwa(Nazwa)) {continue;} //jak nazwa nie jest poprawna, ignoruje komende
            int i=Zmienne_Znajdz(Nazwa); //szuka w tablicy zmiennej o tej nazwie
            if (i<0 && Zmienne_Ile<LIMIT) { //jak nie ma nazwy a jest miejsce w tablicy to robi nowy wpis
            i=Zmienne_Ile;
            Zmienne_Ile+=1;
            }
            if (i>=0) {
                strcpy(Zmienne_Nazwy[i], Nazwa); //zapisuje nazwe
                Zmienne_Wartosci[i]=Wynik; //zapisuje wartość
            }
            continue;
        }
        if (!strncmp(Linia, "/unset ", 7)) { //usunięcie zmiennej
            char Nazwa[32], Nadmiar;
            if (sscanf(Linia+7, "%31s %c", Nazwa, &Nadmiar) != 1) {continue;} //j.w.
            int i=Zmienne_Znajdz(Nazwa); //j.w.
            if (i>=0) { //jak jest
                for (;i<Zmienne_Ile-1; i+=1) {  //pętla przesuwa wszystkie zmienne po danej w dół żeby zakryć lukę
                    strcpy(Zmienne_Nazwy[i], Zmienne_Nazwy[i+1]); //przesuwa nazwe
                    Zmienne_Wartosci[i]=Zmienne_Wartosci[i+1]; //przesuwa wartosc
                }
                Zmienne_Ile-=1; //deklaruje iż straciliśmy właśnie jedną zmienną [*]
            }
            continue;
        }
        char Operator=Linia[0]; //gdy input zaczyna się od operatora, zamiast doklejać liczbę zostanie wykonane działanie
        if (Operator=='+' || Operator=='-' || Operator=='*' || Operator=='/') {
            double Dzialanie=Oblicz(Linia+1); //wzywa funkcję oblicz pomijając pierwszy znak
            if (Blad || (Operator=='/' && Dzialanie==0)) continue; //jak jest błąd albo dzielenie przez zero to skip
            Wynik+=0; //tylko po to, żeby Historia_Zapisz łapał wynik sprzed działania jak w Lab8, patrz niżej
            Historia_Zapisz(Linia); //zapis aktualnego wyniku w historii
            if (Operator=='+') {Wynik+=Dzialanie;} //dodawanie
            if (Operator=='-') {Wynik-=Dzialanie;} //odejmowanie
            if (Operator=='*') {Wynik*=Dzialanie;} //mnożenie
            if (Operator=='/') {Wynik/=Dzialanie;} //dzielenie
            if (isfinite(Wynik)) //itd
                snprintf(Liczba, sizeof(Liczba), "%.10g", Wynik); //itp
            continue;
        }
        double Dzialanie=Oblicz(Linia); //w innym przypadku wpada do głównego przetwarzacza inputu
        if (!Blad) {
            Historia_Zapisz(Linia); //zapis w historii
            Wynik=Dzialanie;
            snprintf(Liczba, sizeof(Liczba), "%.10g", Wynik); //j.w. zmiana na string
        }
    }
    return 0;
}
