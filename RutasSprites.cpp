#include "RutasSprites.h"
#include "Jugador.h"
#include "MaquinaDeEstados.h"
#include <vector>
using namespace std;
void RutasSprites::cargarPNGS(const string& nombre, Jugador& jugador)
{
    if (nombre == "Ryu")        cargarRyu(jugador);
    else if (nombre == "Joseph") cargarJoseph(jugador);
    else if (nombre == "Moon")   cargarMoon(jugador);
    else if (nombre == "Camila") cargarCamila(jugador);
    else
        throw runtime_error("Personaje desconocido: " + nombre);
}

// ===== RYU =====
void RutasSprites::cargarRyu(Jugador& j)
{
    vector<string> ryu_quieto(7);
    ryu_quieto[0]="assets/SpriteR/Quieto/SpriteRQuieto1.png";
    ryu_quieto[1]="assets/SpriteR/Quieto/SpriteRQuieto2.png";
    ryu_quieto[2]="assets/SpriteR/Quieto/SpriteRQuieto3.png";
    ryu_quieto[3]="assets/SpriteR/Quieto/SpriteRQuieto4.png";
    ryu_quieto[4]="assets/SpriteR/Quieto/SpriteRQuieto5.png";
    ryu_quieto[5]="assets/SpriteR/Quieto/SpriteRQuieto6.png";
    ryu_quieto[6]="assets/SpriteR/Quieto/SpriteRQuieto7.png";
    j.agregarAnimacion(Estado::QUIETO, ryu_quieto);

    vector<string> ryu_salto(1);
    ryu_salto[0]="assets/SpriteR/Salto/SpriteRSalto1.png";
    j.agregarAnimacion(Estado::SALTO, ryu_salto);

    vector<string> ryu_patada(5);
    ryu_patada[0]="assets/SpriteR/Patada/SpriteRPatada1.png";
    ryu_patada[1]="assets/SpriteR/Patada/SpriteRPatada2.png";
    ryu_patada[2]="assets/SpriteR/Patada/SpriteRPatada3.png";
    ryu_patada[3]="assets/SpriteR/Patada/SpriteRPatada4.png";
    ryu_patada[4]="assets/SpriteR/Patada/SpriteRPatada5.png";
    j.agregarAnimacion(Estado::ATACAR_PATADA, ryu_patada);

    vector<string> ryu_punio(5);
    ryu_punio[0]="assets/SpriteR/Ataque Punio/SpriteRGolpe1.png";
    ryu_punio[1]="assets/SpriteR/Ataque Punio/SpriteRGolpe2.png";
    ryu_punio[2]="assets/SpriteR/Ataque Punio/SpriteRGolpe3.png";
    ryu_punio[3]="assets/SpriteR/Ataque Punio/SpriteRGolpe4.png";
    ryu_punio[4]="assets/SpriteR/Ataque Punio/SpriteRGolpe5.png";
    j.agregarAnimacion(Estado::ATACAR_PUNIO, ryu_punio);

    vector<string> ryu_cayendo(4);
    ryu_cayendo[0]="assets/SpriteR/Cayendo/SpriteRCayendo1.png";
    ryu_cayendo[1]="assets/SpriteR/Cayendo/SpriteRCayendo2.png";
    ryu_cayendo[2]="assets/SpriteR/Muerte/SpriteRMuerte4.png";
    ryu_cayendo[3]="assets/SpriteR/Muerte/SpriteRMuerte6.png";
    j.agregarAnimacion(Estado::CAYENDO, ryu_cayendo);

    vector<string> ryu_agachado(1);
    ryu_agachado[0]="assets/SpriteR/Agachado/SpriteRAgachado1.png";
    j.agregarAnimacion(Estado::AGACHADO, ryu_agachado);

    vector<string> ryu_corriendo(8);
    ryu_corriendo[0]="assets/SpriteR/Caminando/SpriteRCaminando1.png";
    ryu_corriendo[1]="assets/SpriteR/Caminando/SpriteRCaminando2.png";
    ryu_corriendo[2]="assets/SpriteR/Caminando/SpriteRCaminando3.png";
    ryu_corriendo[3]="assets/SpriteR/Caminando/SpriteRCaminando4.png";
    ryu_corriendo[4]="assets/SpriteR/Caminando/SpriteRCaminando5.png";
    ryu_corriendo[5]="assets/SpriteR/Caminando/SpriteRCaminando6.png";
    ryu_corriendo[6]="assets/SpriteR/Caminando/SpriteRCaminando7.png";
    ryu_corriendo[7]="assets/SpriteR/Caminando/SpriteRCaminando8.png";
    j.agregarAnimacion(Estado::CORRIENDO, ryu_corriendo);

    vector<string> ryu_golpeado(4);
    ryu_golpeado[0]="assets/SpriteR/Golpeado/SpriteRGolpeado1.png";
    ryu_golpeado[1]="assets/SpriteR/Golpeado/SpriteRGolpeado2.png";
    ryu_golpeado[2]="assets/SpriteR/Golpeado/SpriteRGolpeado3.png";
    ryu_golpeado[3]="assets/SpriteR/Golpeado/SpriteRGolpeado4.png";
    j.agregarAnimacion(Estado::GOLPEADO, ryu_golpeado);

    vector<string> ryu_celebrando(7);
    ryu_celebrando[0]="assets/SpriteR/Celebracion/SpriteRCelebracion1.png";
    ryu_celebrando[1]="assets/SpriteR/Celebracion/SpriteRCelebracion2.png";
    ryu_celebrando[2]="assets/SpriteR/Celebracion/SpriteRCelebracion3.png";
    ryu_celebrando[3]="assets/SpriteR/Celebracion/SpriteRCelebracion4.png";
    ryu_celebrando[4]="assets/SpriteR/Celebracion/SpriteRCelebracion3.png";
    ryu_celebrando[5]="assets/SpriteR/Celebracion/SpriteRCelebracion4.png";
    ryu_celebrando[6]="assets/SpriteR/Celebracion/SpriteRCelebracion2.png";
    j.agregarAnimacion(Estado::CELEBRANDO, ryu_celebrando);

    vector<string> ryu_muerte(9);
    ryu_muerte[0]="assets/SpriteR/Muerte/SpriteRMuerte1.png";
    ryu_muerte[1]="assets/SpriteR/Muerte/SpriteRMuerte2.png";
    ryu_muerte[2]="assets/SpriteR/Muerte/SpriteRMuerte3.png";
    ryu_muerte[3]="assets/SpriteR/Muerte/SpriteRMuerte4.png";
    ryu_muerte[4]="assets/SpriteR/Muerte/SpriteRMuerte5.png";
    ryu_muerte[5]="assets/SpriteR/Muerte/SpriteRMuerte6.png";
    ryu_muerte[6]="assets/SpriteR/Muerte/SpriteRMuerte7.png";
    ryu_muerte[7]="assets/SpriteR/Muerte/SpriteRMuerte8.png";
    ryu_muerte[8]="assets/SpriteR/Muerte/SpriteRMuerte9.png";
    j.agregarAnimacion(Estado::MUERTE, ryu_muerte);

    vector<string> ryu_shokeado(6);
    ryu_shokeado[0]="assets/SpriteR/Shokeado/SpriteRShokeado1.png";
    ryu_shokeado[1]="assets/SpriteR/Shokeado/SpriteRShokeado2.png";
    ryu_shokeado[2]="assets/SpriteR/Shokeado/SpriteRShokeado3.png";
    ryu_shokeado[3]="assets/SpriteR/Shokeado/SpriteRShokeado4.png";
    ryu_shokeado[4]="assets/SpriteR/Shokeado/SpriteRShokeado5.png";
    ryu_shokeado[5]="assets/SpriteR/Shokeado/SpriteRShokeado6.png";
    j.agregarAnimacion(Estado::SHOKEADO, ryu_shokeado);
}

// ===== JOSEPH =====
void RutasSprites::cargarJoseph(Jugador& j)
{
    vector<string>joseph_quieto(7);
    joseph_quieto[0]="assets/SpriteJ/Quieto/SpriteJQuieto1.png";
    joseph_quieto[1]="assets/SpriteJ/Quieto/SpriteJQuieto2.png";
    joseph_quieto[2]="assets/SpriteJ/Quieto/SpriteJQuieto3.png";
    joseph_quieto[3]="assets/SpriteJ/Quieto/SpriteJQuieto4.png";
    joseph_quieto[4]="assets/SpriteJ/Quieto/SpriteJQuieto5.png";
    joseph_quieto[5]="assets/SpriteJ/Quieto/SpriteJQuieto6.png";
    joseph_quieto[6]="assets/SpriteJ/Quieto/SpriteJQuieto7.png";
    j.agregarAnimacion(Estado::QUIETO, joseph_quieto);

    vector<string>joseph_salto(1);
    joseph_salto[0]="assets/SpriteJ/Salto/SpriteJSalto1.png";
    j.agregarAnimacion(Estado::SALTO, joseph_salto);

    vector<string>joseph_patada(5);
    joseph_patada[0]="assets/SpriteJ/Patada/SpriteJPatada1.png";
    joseph_patada[1]="assets/SpriteJ/Patada/SpriteJPatada2.png";
    joseph_patada[2]="assets/SpriteJ/Patada/SpriteJPatada3.png";
    joseph_patada[3]="assets/SpriteJ/Patada/SpriteJPatada4.png";
    joseph_patada[4]="assets/SpriteJ/Patada/SpriteJPatada5.png";
    j.agregarAnimacion(Estado::ATACAR_PATADA, joseph_patada);

    vector<string>joseph_punio(11);
    joseph_punio[0]="assets/SpriteJ/Golpe Punio/SpriteJGolpe1.png";
    joseph_punio[1]="assets/SpriteJ/Golpe Punio/SpriteJGolpe2.png";
    joseph_punio[2]="assets/SpriteJ/Golpe Punio/SpriteJGolpe3.png";
    joseph_punio[3]="assets/SpriteJ/Golpe Punio/SpriteJGolpe4.png";
    joseph_punio[4]="assets/SpriteJ/Golpe Punio/SpriteJGolpe5.png";
    joseph_punio[5]="assets/SpriteJ/Golpe Punio/SpriteJGolpe6.png";
    joseph_punio[6]="assets/SpriteJ/Golpe Punio/SpriteJGolpe7.png";
    joseph_punio[7]="assets/SpriteJ/Golpe Punio/SpriteJGolpe8.png";
    joseph_punio[8]="assets/SpriteJ/Golpe Punio/SpriteJGolpe9.png";
    joseph_punio[9]="assets/SpriteJ/Golpe Punio/SpriteJGolpe10.png";
    joseph_punio[10]="assets/SpriteJ/Golpe Punio/SpriteJGolpe11.png";
    j.agregarAnimacion(Estado::ATACAR_PUNIO, joseph_punio);

    vector<string>joseph_cayendo(2);
    joseph_cayendo[0]="assets/SpriteJ/Cayendo/SpriteJCaida1.png";
    joseph_cayendo[1]="assets/SpriteJ/Cayendo/SpriteJCaida2.png";
    j.agregarAnimacion(Estado::CAYENDO, joseph_cayendo);

    vector<string>joseph_agachado(1);
    joseph_agachado[0]="assets/SpriteJ/Agachado/SpriteJAgachado1.png";
    j.agregarAnimacion(Estado::AGACHADO, joseph_agachado);

    vector<string>joseph_corriendo(12);
    joseph_corriendo[0]="assets/SpriteJ/Corre/SpriteJCorre1.png";
    joseph_corriendo[1]="assets/SpriteJ/Corre/SpriteJCorre2.png";
    joseph_corriendo[2]="assets/SpriteJ/Corre/SpriteJCorre3.png";
    joseph_corriendo[3]="assets/SpriteJ/Corre/SpriteJCorre4.png";
    joseph_corriendo[4]="assets/SpriteJ/Corre/SpriteJCorre5.png";
    joseph_corriendo[5]="assets/SpriteJ/Corre/SpriteJCorre6.png";
    joseph_corriendo[6]="assets/SpriteJ/Corre/SpriteJCorre7.png";
    joseph_corriendo[7]="assets/SpriteJ/Corre/SpriteJCorre8.png";
    joseph_corriendo[8]="assets/SpriteJ/Corre/SpriteJCorre9.png";
    joseph_corriendo[9]="assets/SpriteJ/Corre/SpriteJCorre10.png";
    joseph_corriendo[10]="assets/SpriteJ/Corre/SpriteJCorre11.png";
    joseph_corriendo[11]="assets/SpriteJ/Corre/SpriteJCorre12.png";
    j.agregarAnimacion(Estado::CORRIENDO, joseph_corriendo);

    vector<string>joseph_golpeado(3);
    joseph_golpeado[0]="assets/SpriteJ/Golpeado/SpriteJGolpeado1.png";
    joseph_golpeado[1]="assets/SpriteJ/Golpeado/SpriteJGolpeado2.png";
    joseph_golpeado[2]="assets/SpriteJ/Golpeado/SpriteJGolpeado3.png";
    j.agregarAnimacion(Estado::GOLPEADO, joseph_golpeado);

    vector<string>joseph_celebrando(10);
    joseph_celebrando[0]="assets/SpriteJ/Celebracion/SpriteJCelebracion1.png";
    joseph_celebrando[1]="assets/SpriteJ/Celebracion/SpriteJCelebracion2.png";
    joseph_celebrando[2]="assets/SpriteJ/Celebracion/SpriteJCelebracion3.png";
    joseph_celebrando[3]="assets/SpriteJ/Celebracion/SpriteJCelebracion4.png";
    joseph_celebrando[4]="assets/SpriteJ/Celebracion/SpriteJCelebracion5.png";
    joseph_celebrando[5]="assets/SpriteJ/Celebracion/SpriteJCelebracion6.png";
    joseph_celebrando[6]="assets/SpriteJ/Celebracion/SpriteJCelebracion7.png";
    joseph_celebrando[7]="assets/SpriteJ/Celebracion/SpriteJCelebracion3.png";
    joseph_celebrando[8]="assets/SpriteJ/Celebracion/SpriteJCelebracion2.png";
    joseph_celebrando[9]="assets/SpriteJ/Celebracion/SpriteJCelebracion1.png";
    j.agregarAnimacion(Estado::CELEBRANDO, joseph_celebrando);

    vector<string>joseph_muerte(6);
    joseph_muerte[0]="assets/SpriteJ/Muerte/SpriteJMuerte1.png";
    joseph_muerte[1]="assets/SpriteJ/Muerte/SpriteJMuerte2.png";
    joseph_muerte[2]="assets/SpriteJ/Muerte/SpriteJMuerte3.png";
    joseph_muerte[3]="assets/SpriteJ/Muerte/SpriteJMuerte4.png";
    joseph_muerte[4]="assets/SpriteJ/Muerte/SpriteJMuerte5.png";
    joseph_muerte[5]="assets/SpriteJ/Muerte/SpriteJMuerte6.png";
    j.agregarAnimacion(Estado::MUERTE, joseph_muerte);

    vector<string>joseph_shokeado(1);
    joseph_shokeado[0]="assets/SpriteJ/Shokeado/SpriteJShokeado1.png";
    j.agregarAnimacion(Estado::SHOKEADO, joseph_shokeado);
}

// ===== MOON =====
void RutasSprites::cargarMoon(Jugador& j)
{
    vector<string> moon_quieto(1);
    moon_quieto[0]="assets/SpriteM/Quieto/SpriteMQuieto1.png";
    j.agregarAnimacion(Estado::QUIETO, moon_quieto);

    vector<string> moon_salto(1);
    moon_salto[0]="assets/SpriteM/Salto/SpriteMSalto1.png";
    j.agregarAnimacion(Estado::SALTO, moon_salto);

    vector<string> moon_patada(6);
    moon_patada[0]="assets/SpriteM/Patada/SpriteMPatada1.png";
    moon_patada[1]="assets/SpriteM/Patada/SpriteMPatada2.png";
    moon_patada[2]="assets/SpriteM/Patada/SpriteMPatada3.png";
    moon_patada[3]="assets/SpriteM/Patada/SpriteMPatada4.png";
    moon_patada[4]="assets/SpriteM/Patada/SpriteMPatada5.png";
    moon_patada[5]="assets/SpriteM/Patada/SpriteMPatada6.png";
    j.agregarAnimacion(Estado::ATACAR_PATADA, moon_patada);

    vector<string> moon_punio(8);
    moon_punio[0]="assets/SpriteM/Ataque Punio/SpriteMGolpe1.png";
    moon_punio[1]="assets/SpriteM/Ataque Punio/SpriteMGolpe2.png";
    moon_punio[2]="assets/SpriteM/Ataque Punio/SpriteMGolpe3.png";
    moon_punio[3]="assets/SpriteM/Ataque Punio/SpriteMGolpe4.png";
    moon_punio[4]="assets/SpriteM/Ataque Punio/SpriteMGolpe5.png";
    moon_punio[5]="assets/SpriteM/Ataque Punio/SpriteMGolpe4.png";
    moon_punio[6]="assets/SpriteM/Ataque Punio/SpriteMGolpe3.png";
    moon_punio[7]="assets/SpriteM/Ataque Punio/SpriteMGolpe1.png";
    j.agregarAnimacion(Estado::ATACAR_PUNIO, moon_punio);

    vector<string> moon_cayendo(8);
    moon_cayendo[0]="assets/SpriteM/Cayendo/SpriteMCayendo1.png";
    moon_cayendo[1]="assets/SpriteM/Cayendo/SpriteMCayendo2.png";
    moon_cayendo[2]="assets/SpriteM/Cayendo/SpriteMCayendo3.png";
    moon_cayendo[3]="assets/SpriteM/Cayendo/SpriteMCayendo4.png";
    moon_cayendo[4]="assets/SpriteM/Cayendo/SpriteMCayendo5.png";
    moon_cayendo[5]="assets/SpriteM/Cayendo/SpriteMCayendo6.png";
    moon_cayendo[6]="assets/SpriteM/Cayendo/SpriteMCayendo7.png";
    moon_cayendo[7]="assets/SpriteM/Cayendo/SpriteMCayendo8.png";
    j.agregarAnimacion(Estado::CAYENDO, moon_cayendo);

    vector<string> moon_agachado(1);
    moon_agachado[0]="assets/SpriteM/Agachado/SpriteMAgachado1.png";
    j.agregarAnimacion(Estado::AGACHADO, moon_agachado);

    vector<string> moon_corriendo(6);
    moon_corriendo[0]="assets/SpriteM/Run/SpriteMRun1.png";
    moon_corriendo[1]="assets/SpriteM/Run/SpriteMRun2.png";
    moon_corriendo[2]="assets/SpriteM/Run/SpriteMRun3.png";
    moon_corriendo[3]="assets/SpriteM/Run/SpriteMRun4.png";
    moon_corriendo[4]="assets/SpriteM/Run/SpriteMRun5.png";
    moon_corriendo[5]="assets/SpriteM/Run/SpriteMRun6.png";
    j.agregarAnimacion(Estado::CORRIENDO, moon_corriendo);

    vector<string> moon_golpeado(3);
    moon_golpeado[0]="assets/SpriteM/Golpeado/SpriteMGolpeado1.png";
    moon_golpeado[1]="assets/SpriteM/Golpeado/SpriteMGolpeado2.png";
    moon_golpeado[2]="assets/SpriteM/Golpeado/SpriteMGolpeado3.png";
    j.agregarAnimacion(Estado::GOLPEADO, moon_golpeado);

    vector<string> moon_celebrando(8);
    moon_celebrando[0]="assets/SpriteM/Celebracion/SpriteMCelebracion1.png";
    moon_celebrando[1]="assets/SpriteM/Celebracion/SpriteMCelebracion2.png";
    moon_celebrando[2]="assets/SpriteM/Celebracion/SpriteMCelebracion2.png";
    moon_celebrando[3]="assets/SpriteM/Celebracion/SpriteMCelebracion3.png";
    moon_celebrando[4]="assets/SpriteM/Celebracion/SpriteMCelebracion3.png";
    moon_celebrando[5]="assets/SpriteM/Celebracion/SpriteMCelebracion2.png";
    moon_celebrando[6]="assets/SpriteM/Celebracion/SpriteMCelebracion2.png";
    moon_celebrando[7]="assets/SpriteM/Celebracion/SpriteMCelebracion1.png";
    j.agregarAnimacion(Estado::CELEBRANDO, moon_celebrando);

    vector<string> moon_muerte(4);
    moon_muerte[0]="assets/SpriteM/Muerte/SpriteMMuerto1.png";
    moon_muerte[1]="assets/SpriteM/Muerte/SpriteMMuerto2.png";
    moon_muerte[2]="assets/SpriteM/Muerte/SpriteMMuerto3.png";
    moon_muerte[3]="assets/SpriteM/Muerte/SpriteMMuerto4.png";
    j.agregarAnimacion(Estado::MUERTE, moon_muerte);

    vector<string> moon_shokeado(2);
    moon_shokeado[0]="assets/SpriteM/Shokeado/SpriteMShokeado1.png";
    moon_shokeado[1]="assets/SpriteM/Shokeado/SpriteMShokeado2.png";
    j.agregarAnimacion(Estado::SHOKEADO, moon_shokeado);
}

// ===== CAMILA =====
void RutasSprites::cargarCamila(Jugador& j)
{
    vector<string>camila_quieto(7);
    camila_quieto[0]="assets/SpriteC/SpriteC1.png";
    camila_quieto[1]="assets/SpriteC/SpriteC2.png";
    camila_quieto[2]="assets/SpriteC/SpriteC3.png";
    camila_quieto[3]="assets/SpriteC/SpriteC4.png";
    camila_quieto[4]="assets/SpriteC/SpriteC5.png";
    camila_quieto[5]="assets/SpriteC/SpriteC6.png";
    camila_quieto[6]="assets/SpriteC/SpriteC7.png";
    j.agregarAnimacion(Estado::QUIETO, camila_quieto);

    vector<string>camila_salto(1);
    camila_salto[0]="assets/SpriteC/Salto/SpriteCSalto1.png";
    j.agregarAnimacion(Estado::SALTO, camila_salto);

    vector<string>camila_patada(6);
    camila_patada[0]="assets/SpriteC/Patada/SpriteCPatada1.png";
    camila_patada[1]="assets/SpriteC/Patada/SpriteCPatada2.png";
    camila_patada[2]="assets/SpriteC/Patada/SpriteCPatada3.png";
    camila_patada[3]="assets/SpriteC/Patada/SpriteCPatada4.png";
    camila_patada[4]="assets/SpriteC/Patada/SpriteCPatada5.png";
    camila_patada[5]="assets/SpriteC/Patada/SpriteCPatada6.png";
    j.agregarAnimacion(Estado::ATACAR_PATADA, camila_patada);

    vector<string>camila_punio(7);
    camila_punio[0]="assets/SpriteC/Golpe Punio/SpriteCPunio1.png";
    camila_punio[1]="assets/SpriteC/Golpe Punio/SpriteCPunio2.png";
    camila_punio[2]="assets/SpriteC/Golpe Punio/SpriteCPunio3.png";
    camila_punio[3]="assets/SpriteC/Golpe Punio/SpriteCPunio4.png";
    camila_punio[4]="assets/SpriteC/Golpe Punio/SpriteCPunio5.png";
    camila_punio[5]="assets/SpriteC/Golpe Punio/SpriteCPunio6.png";
    camila_punio[6]="assets/SpriteC/Golpe Punio/SpriteCPunio7.png";
    j.agregarAnimacion(Estado::ATACAR_PUNIO, camila_punio);

    vector<string>camila_cayendo(7);
    camila_cayendo[0]="assets/SpriteC/Cayendo/SpriteCCaida1.png";
    camila_cayendo[1]="assets/SpriteC/Cayendo/SpriteCCaida2.png";
    camila_cayendo[2]="assets/SpriteC/Cayendo/SpriteCCaida3.png";
    camila_cayendo[3]="assets/SpriteC/Cayendo/SpriteCCaida4.png";
    camila_cayendo[4]="assets/SpriteC/Cayendo/SpriteCCaida5.png";
    camila_cayendo[5]="assets/SpriteC/Muerte/SpriteCMuerte7.png";
    camila_cayendo[6]="assets/SpriteC/Muerte/SpriteCMuerte8.png";
    j.agregarAnimacion(Estado::CAYENDO, camila_cayendo);

    vector<string>camila_agachado(1);
    camila_agachado[0]="assets/SpriteC/Agachado/SpriteCAgachado1.png";
    j.agregarAnimacion(Estado::AGACHADO, camila_agachado);

    vector<string>camila_corriendo(12);
    camila_corriendo[0]="assets/SpriteC/Caminando/SpriteCCamina1.png";
    camila_corriendo[1]="assets/SpriteC/Caminando/SpriteCCamina2.png";
    camila_corriendo[2]="assets/SpriteC/Caminando/SpriteCCamina3.png";
    camila_corriendo[3]="assets/SpriteC/Caminando/SpriteCCamina4.png";
    camila_corriendo[4]="assets/SpriteC/Caminando/SpriteCCamina5.png";
    camila_corriendo[5]="assets/SpriteC/Caminando/SpriteCCamina6.png";
    camila_corriendo[6]="assets/SpriteC/Caminando/SpriteCCamina7.png";
    camila_corriendo[7]="assets/SpriteC/Caminando/SpriteCCamina8.png";
    camila_corriendo[8]="assets/SpriteC/Caminando/SpriteCCamina9.png";
    camila_corriendo[9]="assets/SpriteC/Caminando/SpriteCCamina10.png";
    camila_corriendo[10]="assets/SpriteC/Caminando/SpriteCCamina11.png";
    camila_corriendo[11]="assets/SpriteC/Caminando/SpriteCCamina12.png";
    j.agregarAnimacion(Estado::CORRIENDO, camila_corriendo);

    vector<string>camila_golpeado(2);
    camila_golpeado[0]="assets/SpriteC/Golpeado/SpriteCGolpeado1.png";
    camila_golpeado[1]="assets/SpriteC/Golpeado/SpriteCGolpeado2.png";
    j.agregarAnimacion(Estado::GOLPEADO, camila_golpeado);

    vector<string>camila_celebrando(17);
    camila_celebrando[0]="assets/SpriteC/Celebracion/SpriteCCelebrando1.png";
    camila_celebrando[1]="assets/SpriteC/Celebracion/SpriteCCelebrando2.png";
    camila_celebrando[2]="assets/SpriteC/Celebracion/SpriteCCelebrando3.png";
    camila_celebrando[3]="assets/SpriteC/Celebracion/SpriteCCelebrando4.png";
    camila_celebrando[4]="assets/SpriteC/Celebracion/SpriteCCelebrando5.png";
    camila_celebrando[5]="assets/SpriteC/Celebracion/SpriteCCelebrando6.png";
    camila_celebrando[6]="assets/SpriteC/Celebracion/SpriteCCelebrando7.png";
    camila_celebrando[7]="assets/SpriteC/Celebracion/SpriteCCelebrando8.png";
    camila_celebrando[8]="assets/SpriteC/Celebracion/SpriteCCelebrando9.png";
    camila_celebrando[9]="assets/SpriteC/Celebracion/SpriteCCelebrando9.png";
    camila_celebrando[10]="assets/SpriteC/Celebracion/SpriteCCelebrando10.png";
    camila_celebrando[11]="assets/SpriteC/Celebracion/SpriteCCelebrando11.png";
    camila_celebrando[12]="assets/SpriteC/Celebracion/SpriteCCelebrando12.png";
    camila_celebrando[13]="assets/SpriteC/Celebracion/SpriteCCelebrando12.png";
    camila_celebrando[14]="assets/SpriteC/Celebracion/SpriteCCelebrando7.png";
    camila_celebrando[15]="assets/SpriteC/Celebracion/SpriteCCelebrando6.png";
    camila_celebrando[16]="assets/SpriteC/Celebracion/SpriteCCelebrando5.png";
    j.agregarAnimacion(Estado::CELEBRANDO, camila_celebrando);

    vector<string> camila_muerte(9);
    camila_muerte[0]="assets/SpriteC/Muerte/SpriteCMuerte1.png";
    camila_muerte[1]="assets/SpriteC/Muerte/SpriteCMuerte2.png";
    camila_muerte[2]="assets/SpriteC/Muerte/SpriteCMuerte3.png";
    camila_muerte[3]="assets/SpriteC/Muerte/SpriteCMuerte4.png";
    camila_muerte[4]="assets/SpriteC/Muerte/SpriteCMuerte5.png";
    camila_muerte[5]="assets/SpriteC/Muerte/SpriteCMuerte6.png";
    camila_muerte[6]="assets/SpriteC/Muerte/SpriteCMuerte7.png";
    camila_muerte[7]="assets/SpriteC/Muerte/SpriteCMuerte8.png";
    camila_muerte[8]="assets/SpriteC/Muerte/SpriteCMuerte9.png";
    j.agregarAnimacion(Estado::MUERTE, camila_muerte);

    vector<string> camila_shokeado(4);
    camila_shokeado[0]="assets/SpriteC/Shokeado/SpriteCShokeado1.png";
    camila_shokeado[1]="assets/SpriteC/Shokeado/SpriteCShokeado2.png";
    camila_shokeado[2]="assets/SpriteC/Shokeado/SpriteCShokeado3.png";
    camila_shokeado[3]="assets/SpriteC/Shokeado/SpriteCShokeado4.png";
    j.agregarAnimacion(Estado::SHOKEADO, camila_shokeado);
}
