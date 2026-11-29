/*6. Napisati program koji èita datoteku racuni.txt u kojoj su zapisani nazivi svih datoteka koji
predstavljaju pojedini raèun.Na poèetku svake datoteke je zapisan datum u kojem vremenu je
raèun izdat u formatu YYYY - MM - DD.Svaki sljedeæi red u datoteci predstavlja artikl u formatu
naziv, kolièina, cijena.Potrebno je formirati vezanu listu raèuna sortiranu po datumu.Svaki èvor
vezane liste sadržava vezanu listu artikala sortiranu po nazivu artikla.Nakon toga potrebno je
omoguæiti upit kojim æe korisnik saznati koliko je novaca sveukupno potrošeno na specifièni
artikl u odreðenom vremenskom razdoblju i u kojoj je kolièini isti kupljen.*/

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 256
#define MAX_NAME 64

//struktura za artikl(unutarnja vezana lista)
typedef struct _artikl* PositionArtikl;
typedef struct _artikl {
	char naziv[MAX_NAME];
	int kolicina;
	double cijena;
	PositionArtikl next;
}Artikl;

//struktura za racun(vanjska vezana lista)
typedef struct _racun* PositionRacun;
typedef struct _racun {
	char datum[11]; //format datuma zadan kao YYYY MM DD
	Artikl headArtikli; //svaki pojedini cvor racuna u sebi ima ugradenu praznu glavu za svoju vezanu listu artikala
	PositionRacun next;
}Racun;



//deklaracija fja
int ucitajSveRacune(PositionRacun head, const char* imeDatoteke);
int ucitajPojediniRacun(PositionRacun head, const char* imeDatoteke);
PositionRacun pronadiIliDodajRacun(PositionRacun head, const char* datum);
int dodajArtiklSortirano(PositionArtikl head, const char* naziv, int kolicina, double cijena);
void pretraziPotrosnju(PositionRacun head);
void ispisiSve(PositionRacun head);
void oslobodiMem(PositionRacun head);

//cita popis datoteka iz racuni.txt i obraduje svaku dat posebno 
int ucitajSveRacune(PositionRacun head, const char*imeDatoteke) {
	FILE* fp = fopen(imeDatoteke, "r"); //otvaranje dat
	if (!fp) {
		printf("Nemoze se otvoriti racuni.txt\n"); //provjera
		return -1;
	}
	char nazivDatotekeRacuna[MAX_NAME]; //privremeno spremanje naziva datoteke racuna
	while (fscanf(fp, " %63s", nazivDatotekeRacuna) == 1) { //cita po datoteci sve dok ne ucita tocno 1 naziv datoteke// razmak ispred %63s- da preskoci sve bjeline prije pocetka naziva dat// najvise 63 znaka bez razmaka
		if (ucitajPojediniRacun(head, nazivDatotekeRacuna) != 0) { //za procitani naziv poziv funkcije ucitajPojediniRacun i prosljeduje joj head i naziv dat
			printf("Upozorenje, problem s datotekom\n"); //!= slucaj kad fja javi gresku, vraca upozorenje nema prekida programa
		}
	}
	fclose(fp);
	return 0;
}

//cita datum i sve artikle iz jednog racuna
int ucitajPojediniRacun(PositionRacun head, const char* imeDatoteke) {
	FILE* fp = fopen(imeDatoteke, "r"); //citanje i otvaranje
	if (!fp) {
		printf("Ne mogu otvoriti datoteku racuna\n"); //provjera
		return -1;
	}
	char datum[11]; //polje za datum 
	if (fscanf(fp, "%10s", datum) != 1) { //cita datum iz datoteke ako ne procita tocno 1 stavku 
		fclose(fp);
		return -1;
	}
	//pronalazak postojeceg racuna s tim datumom ili se stvara novi na sortiranom mjestu
	PositionRacun trenutniRacun = pronadiIliDodajRacun(head, datum);
	//poziv pom fje koja u sortiranoj listi racuna trazi cvor s datumom
	//ako ga ne nade alocira novi, ubacuje i pokazivac na njega
	if (!trenutniRacun) {
		fclose(fp);
		return -1;
	}

	char linija[MAX_LINE]; //ucitavanje cijelog retka dat
	char naziv[MAX_NAME];
	int kolicina = 0;
	double cijena = 0.0;

	//preskacemo ostatak prvog retka nakon datuma
	fgets(linija, sizeof(linija), fp);

	//citamo artikle red po red u formatu:naziv, kolicina, cijena
	while (fgets(linija, sizeof(linija), fp)) {
		//%63[^,] cita sve znakove do zareza, omogucuje razmake u nazivu artikla
		if (sscanf(linija, "%63[^,], %d, %lf", naziv, &kolicina, &cijena) == 3) { 
			//3 podatka, d preskalce zarez i razmake te cita cijeli broj u kolicina i prosljeduje adresu u &kolicina
			//lf presk zarez i razm te cita dec broj dvostruke preciznosti u cijena i adresa u &cijena
			dodajArtiklSortirano(&trenutniRacun->headArtikli, naziv, kolicina, cijena); //ubacivanje artikla u sort vezanu listu artkala unutar trenutniRacun
		}
	}
	fclose(fp);
	return 0;
}
//sort unos racuna po datumu
//stil pisanja racuna omogucuje strcmp usporedbu
PositionRacun pronadiIliDodajRacun(PositionRacun head, const char* datum) {
	PositionRacun prev = head;
	PositionRacun curr = head->next; //prvi stvarni cvor liste

	while (curr != NULL && strcmp(curr->datum, datum) < 0) { //po petlji dok je datum manji od trazenog
		prev = curr;
		curr = curr->next;
	}
	//ako vec postoji racun s istim datumom samo ga vratimo i u njega unosimo art
	if (curr != NULL && strcmp(curr->datum, datum) == 0) {
		return curr; //vracamo kako bi noci artikli dodali u taj postojeci racun s tin datumom
	}
	PositionRacun novi = (PositionRacun)malloc(sizeof(Racun)); //alokacija
	if (!novi) {
		printf("Greska pri alokaciji mem\n");//provjeraq alok
		return NULL;
	}
	strcpy(novi->datum, datum);
	novi->headArtikli.next = NULL;//lista artikala na pocetku prszna

	novi->next = curr; //novi cvor pokazuje na curr(el koji treba doci iza nvog
	prev->next = novi; //povezuje prethodni da poikazuje na novi
	//cvor uspj ubacen izmedu prev i curr

	return novi; //vraca novoubaceni cvor 

}
//sort unos artikala po nazivu
//ako isti artkl vec postjoi na istom racunu zbraja se kolicina samo
int dodajArtiklSortirano(PositionArtikl head, const char* naziv, int kolicina, double cijena) {
	PositionArtikl prev = head;
	PositionArtikl curr = head->next;

	while (curr != NULL && strcmp(curr->naziv, naziv) < 0) { //po listi dok je manji
		prev = curr;
		curr = curr->next;
	}
	//isti postoji s istom cijenom na tom racunu-povecanje kol
	if (curr != NULL && strcmp(curr->naziv, naziv) == 0 && curr->cijena == cijena) {
		curr->kolicina += kolicina;
		return 0;
	}
	PositionArtikl novi = (PositionArtikl)malloc(sizeof(Artikl)); //alok mem
	if (!novi) {
		printf("Greskla pri alokaciji memorije\n");//provjera
		return -1;
	}
	strcpy(novi->naziv, naziv);
	novi->kolicina = kolicina;
	novi->cijena = cijena;

	novi->next = curr; //povezivanje cvora u listu
	prev->next = novi;

	return 0;
}
//korisnicni upit za odredeni artikl i vremensko razdobolje
void pretraziPotrosnju(PositionRacun head) {
	char trazeniArtikl[MAX_NAME];
	char datumOd[11];
	char datumDo[11];

	printf("\nPretraga potrosnje\n");
	printf("Unesite naziv artkla:");
	scanf(" %63[^\n]", trazeniArtikl);

	printf("Unesite pocetni datum u formatu YYYY-MM-DD:");
	scanf("%10s", datumOd);

	printf("unesite zavrsni datum:");
	scanf("%10s", datumDo);

	int ukupnaKolicina = 0;
	double ukupnaCijena = 0.0;

	PositionRacun r = head->next;
	while (r != NULL) {
		//buduci da je lista sortirana mozemo prekinuti cim prodemo datumDo
		if (strcmp(r->datum, datumDo) > 0) {
			break;
		}
		if (strcmp(r->datum, datumOd) >= 0) { //obradujemo racun samo ako njegov datum unutar ili jednak poc datumu vrem razdb
			PositionArtikl a = r->headArtikli.next;//pok a od prvog stvarnog art unutar tren racuna
			while (a != NULL) {
				int cmp = strcmp(a->naziv, trazeniArtikl); //usp naziva artikla na racunu s trazenim nazivom i rezul sdprema u cmp
				if (cmp == 0) { //pronaden je artikl
					ukupnaKolicina += a->kolicina;
					ukupnaCijena += a->kolicina * a->cijena;
				}
				else if (cmp > 0) {
					//artikli su sortirani vec abecedno nema potrebe traziti dalje
					break;
				}
				a = a->next;
			}
		}
		r = r->next;
	}
	printf("Rezultat za artikl '%s' (%s do %s): \n", trazeniArtikl, datumOd, datumDo);
	printf("Ukupna kupljena kolicina:%d\n", ukupnaKolicina);
	printf("Sveukupno potroseno novca: %.2lf eura\n", ukupnaCijena);

}

//ispis struk
void ispisiSve(PositionRacun head) {
	PositionRacun r = head->next;
	while (r != NULL) {
		printf("Datum: %s\n", r->datum);
		PositionArtikl a = r->headArtikli.next;
		while (a != NULL) {
			printf("-%-15s| kol: %3d | cijena: %.2lf\n", a->naziv, a->kolicina, a->cijena);
			a = a->next;
		}
		r = r->next;
	}

}

//brisanje
//prvo un liste art pa cvorovi racuna
void oslobodiMem(PositionRacun head) {
	PositionRacun tempRacun = NULL;
	while (head->next != NULL) {
		tempRacun = head->next;

		//osl svih art unutar tren racuna
		PositionArtikl tempArtikl = NULL;
		while (tempRacun->headArtikli.next != NULL) {
			tempArtikl = tempRacun->headArtikli.next;
			tempRacun->headArtikli.next = tempArtikl->next;
			free(tempArtikl);
		}
		head->next = tempRacun->next;
		free(tempRacun);
	}
}

int main() {
	Racun headRacuni = { .datum = "", .next = NULL };
	headRacuni.headArtikli.next = NULL;

	if (ucitajSveRacune(&headRacuni, "racuni.txt") != 0) {
		printf("Greska pri ucitavanju datoteke\n");
		return 1;
	}

	printf("Ucitani racuni:\n");
	ispisiSve(&headRacuni);

	//upit korisnika
	pretraziPotrosnju(&headRacuni);

	oslobodiMem(&headRacuni);

	return 0;
}