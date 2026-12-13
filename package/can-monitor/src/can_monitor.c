/* can_monitor.c - Moniteur de defauts CAN (SocketCAN) */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <linux/can/raw.h>

#define ID_TEMP    0x100   /* octet 0 = temperature moteur en degres C   */
#define ID_VOLT    0x200   /* octet 0 = tension batterie en dixiemes de V */
#define TEMP_MAX   90      /* 90 C                                        */
#define VOLT_MIN   110     /* 11.0 V                                      */
#define VOLT_MAX   145     /* 14.5 V                                      */
#define TIMEOUT_S  2       /* 2 s sans trame = defaut de communication    */
static FILE *fichier_log;

/* Affiche une alerte a l'ecran et l'ecrit dans le fichier log */
static void alerte(const char *msg)
{
    char date[32];
    time_t t = time(NULL);
    strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", localtime(&t));
    printf("[%s] ALERTE: %s\n", date, msg);
    fflush(stdout);
    if (fichier_log) {
        fprintf(fichier_log, "[%s] ALERTE: %s\n", date, msg);
        fflush(fichier_log);
    }
}
int main(int argc, char *argv[])
{
    const char *interface = (argc > 1) ? argv[1] : "vcan0";
    char msg[128];

    /* 1. Ouvrir un socket CAN (comme une "prise" sur le bus) */
    int s = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (s < 0) { perror("socket"); return 1; }

    /* 2. Trouver le numero de l'interface (ex: vcan0) */
    struct ifreq ifr;
    strncpy(ifr.ifr_name, interface, IFNAMSIZ - 1);
    ifr.ifr_name[IFNAMSIZ - 1] = '\0';
    if (ioctl(s, SIOCGIFINDEX, &ifr) < 0) { perror("ioctl"); return 1; }

    /* 3. Brancher le socket sur cette interface */
    struct sockaddr_can addr = {0};
    addr.can_family  = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;
    if (bind(s, (struct sockaddr *)&addr, sizeof addr) < 0) { perror("bind"); return 1; }

    /* 4. read() attend 500 ms maximum, pour pouvoir detecter le timeout */
    struct timeval tv = { .tv_sec = 0, .tv_usec = 500000 };
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);

    fichier_log = fopen("/var/log/can_monitor.log", "a");
    printf("can_monitor: ecoute sur %s\n", interface);
time_t derniere_trame = time(NULL);
    int bus_perdu = 0;
    struct can_frame trame;

    /* 5. Boucle infinie : lire les trames et verifier les defauts */
    while (1) {
        ssize_t n = read(s, &trame, sizeof trame);

        if (n == sizeof trame) {
            derniere_trame = time(NULL);
            if (bus_perdu) {
                alerte("communication CAN retablie");
                bus_perdu = 0;
            }

            /* Defaut 1 : surchauffe moteur */
            if (trame.can_id == ID_TEMP && trame.can_dlc >= 1 && trame.data[0] > TEMP_MAX) {
                snprintf(msg, sizeof msg, "surchauffe moteur %d C (max %d C)",
                         trame.data[0], TEMP_MAX);
                alerte(msg);
            }

            /* Defaut 2 : tension batterie hors plage */
            if (trame.can_id == ID_VOLT && trame.can_dlc >= 1 &&
                (trame.data[0] < VOLT_MIN || trame.data[0] > VOLT_MAX)) {
                snprintf(msg, sizeof msg, "tension batterie %d.%d V hors plage [11.0 - 14.5 V]",
                         trame.data[0] / 10, trame.data[0] % 10);
                alerte(msg);
            }
        }

        /* Defaut 3 : plus aucune trame depuis 2 s */
        if (!bus_perdu && time(NULL) - derniere_trame >= TIMEOUT_S) {
            alerte("timeout : aucune trame CAN depuis 2 s");
            bus_perdu = 1;
        }
    }
}
