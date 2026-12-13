# Notes per a la propera acta de Galaga 3D

**Grup 03 · Reunió del 14 de desembre de 2026**

Notes de l’11 de desembre, actualitzades el 12 de desembre.

## Estat que volem recollir a l’acta 10

Estimem l’avanç del projecte en un **95 %**. Ja tenim un MVP funcional. Podem passar d’una formació al corredor de meteorits, triar millores entre sectors i combatre el cap en òrbita. Mantenim el percentatge de l’11 de desembre fins que puguem valorar els canvis en grup.

| Àmbit | Avanç estimat l’11 de desembre | Què ens queda per comprovar a la reunió |
| --- | ---: | --- |
| Vol | 95 % | Provar si ens podem aturar davant d’un pas estret del corredor quan també estem pujant. |
| Cabina | 95 % | Comprovar si es distingeix des del fons de l’aula quin propulsor està actiu. |
| Radar | 95 % | Canviar de blanc amb la formació de 52 naus i comprovar si el cercle groc deixa veure els punts del costat. |
| Documentació | 95 % | Assajar els cinc minuts amb els sis torns i concretar les aportacions individuals per a la memòria. |

## Millores del 12 de desembre per a l’acta 10

- **Frenada al corredor.** Amb el motor bàsic a velocitat màxima, la nau recorre 0,375 unitats laterals fins a aturar-se. Abans en recorria 0,50. Ara la distància és la mateixa si també pugem. Un cop aturats tenim 0,14 s per deixar anar la tecla abans de canviar de sentit.
- **Cabina i radar.** Hem allargat les llums dels propulsors i la barra de deriva. El radar és més gran i el cercle groc ocupa menys espai. Els punts blaus indiquen les naus en formació i els taronges destaquen el cap i les naus que preparen o fan un picat. [Acceleració](../Capturas_final/66-cabina-empuje.png) · [Frenada](../Capturas_final/67-cabina-frenada.png)
- **Moviment i impactes.** Hem afegit partícules de pols a prop de la nau per veure com ens desplacem respecte del fons. Les espurnes surten al punt del recorregut on s’ha detectat el primer contacte, fins i tot si el projectil desapareix abans d’acabar el pas de simulació.
- **Avís del cap.** Hem integrat el moviment de les ales que teníem pendent al Control 2. S’aixequen fins a 19° durant els 1,55 s de càrrega i tornen a baixar quan s’expandeix l’ona. El volum de col·lisió es manté fix. [Inici de l’avís](../Capturas_final/68-alas-reposo.png) · [Final de la càrrega](../Capturas_final/69-alas-carga.png)
- **Dificultat progressiva.** A la segona formació, les naus ja volen i disparen més de pressa. Després de cada cap guanyen resistència i poden arribar a disparar fins a tres naus alhora. En mode Normal, el cap passa de 64 punts de vida a 120 i després a 176. A partir de l’amenaça 2 també dispara mentre s’expandeix l’ona. Hem mantingut els 1,55 s d’avís de les ales. [Segona volta](../Capturas_final/70-ritmo-segunda-vuelta.png)
- **Defensa.** Hem actualitzat la guia i el guió. A la presentació comparem dos passos de l’ona a radi 16, resseguim el picat d’una nau del quadrat, comparem els vectors de control de la primera i la cinquena nau de la fila i mostrem com calculem el primer contacte. Acabem amb una demostració de la cabina.

**Comprovacions.** Han passat les 231 comprovacions de la simulació i la [verificació gràfica](../Capturas_final/render-report.txt). Hem comprovat la frenada i les salves del cap a 30, 60 i 120 passos per segon. També hem comparat dues maneres de jugar amb el pilot automàtic, vuit llavors i els dos nivells de dificultat. Queda pendent la prova amb els companys i el projector de l’aula.

## Canvis que ja constaven a les notes de l’11 de desembre

- **Vol lateral.** Amb D, la nau accelera cap a la dreta. Quan deixem la tecla, continua lliscant. Amb A, el propulsor contrari la frena i, si mantenim la tecla, la nau arrenca cap a l’esquerra. Des de fora es veuen els dolls laterals. Des de dins s’il·lumina el costat de la cabina que està empenyent. La barra de deriva indica cap a on encara ens movem. [Empenta](../Capturas_final/66-cabina-empuje.png) · [Frenada](../Capturas_final/67-cabina-frenada.png)
- **Vista en primera persona.** Durant el combat, C alterna entre la vista exterior i la cabina. El radar encercla en groc l’enemic que tenim sota la mira. Si apuntem a un altre enemic, el cercle canvia de contacte. Si apuntem al buit, desapareix. [Mira i radar](../Capturas_final/65-cabina-radar.png)
- **Òrbita i camp de visió.** El gir amb les fletxes té acceleració i frenada. La càmera acompanya la nau quan passa de cap per avall. Un camp de visió més ample i els avisos al marge ajuden a recuperar els enemics que surten de la pantalla. [Vol invertit](../Capturas_final/58-vuelo-invertido.png) · [Avís lateral](../Capturas_final/63-aviso-fuera-de-campo.png)
- **Ona del cap i interfície.** El front lluminós fa visible l’expansió. La barra mostra en vermell ratllat la zona de pas, en verd la zona segura i en blanc la posició del pilot. S’han reduït les bandes superior i inferior del HUD. [Contacte amb l’ona](../Capturas_final/52-onda-contacto.png) · [Pas segur](../Capturas_final/53-onda-paso-seguro.png)

## Aportacions per recollir a la reunió

El repartiment segueix les responsabilitats del Control 2 i de les actes anteriors. L’acta 9 ja es va enviar. Per redactar l’acta 10, podem partir dels antecedents de la segona columna i concretar amb cada membre la seva aportació a la versió actual. [Acta 9](Acta_9_Galaga3D_2026-12-10.pdf) · [Guia de l’equip](../GUIA_EQUIPO.md)

| Membre | Antecedent que consta al seguiment anterior | Aportació d’aquesta versió per concretar |
| --- | --- | --- |
| Amin | Responsable del disseny del joc i de les regles del combat orbital. | Part del treball sobre les zones de perill i els marges per esquivar l’ona. |
| Pablo | Va preparar amb el Ferran l’escena del cap a radi fix. | Part del treball sobre l’aspecte del front i la lectura de l’avís des de diferents angles. |
| Ferran | Va preparar amb el Pablo l’escena orbital i va treballar en la interfície i les corbes de vol. | Quins ajustos va fer en el gir, la deriva, la frenada i la càmera. |
| Iker | Va provar el tret simple contra el cap des de dos angles. | Quina part va fer perquè la mira, el contacte del radar i el tret coincidissin. |
| Oriol | Va revisar amb el David l’efecte de l’armadura al Control 2. | Quins ajustos de la frenada i dels indicadors de cabina ha revisat amb el grup. |
| David | Ha portat la memòria i la presentació, i va revisar l’armadura amb l’Oriol. | Quines captures o explicacions de la nova versió va preparar per a la memòria. |

## 13 de desembre · Proves de vol per a l’acta 10

**Gir de les files.** Al primer atac de la llavor 1, amb el pilot quiet i dificultat Normal, el canvi màxim de direcció en 100 ms ha baixat de 103,91° a 39,05°. Hem mesurat la trajectòria en 3D al tram compartit. El morro gira amb un límit propi. La fila fa servir Catmull–Rom centrípeta amb tangents fixades a les dues unions amb la Bézier. El temps de cada tram depèn de la distància i del gir. La maniobra manté els 7,70 s de base i les naus surten amb 0,70 s de diferència.

**Codi i defensa.** Hem separat el moviment de les naus, la comprovació de la línia de tir i la preparació de l’atac següent. Hem substituït les condicions encadenades per passos explícits i hem escrit els decimals complets. La diapositiva 4 mostra la trajectòria nova. La guia de Ferran explica com s’enllacen les velocitats a G i per què encara es podia veure un gir sobtat amb continuïtat C¹.

**Comprovacions.** Han passat 234 proves de lògica i 121 comprovacions de la verificació gràfica de Windows. Les tres proves de lògica noves cobreixen els punts i els temps de pas, el gir màxim i la velocitat a les dues portes. El pilot automàtic que fa les captures ara recorre l’oval a 0,5 rad/s perquè esquivi la primera fila. Les 25 naus es reagrupen després de cadascun dels tres atacs. Queda pendent recollir la valoració dels companys durant l’assaig.

## Gir orbital i captura del prisma del 13 de desembre

Quan deixem anar una fletxa, la nau conserva la velocitat de gir. Amb la fletxa contrària la frenem. A la velocitat màxima d’1,25 rad/s, triga 0,125 s a aturar-se. Tenim 0,14 s per deixar anar la tecla abans que comenci a girar cap a l’altre costat. També funciona amb Majúscules i WASD. Podem frenar un eix sense aturar el gir de l’altre.

A la diapositiva 4 hem marcat les cinc naus de la fila 0 sobre una [captura del prisma](../Capturas_final/71-prisma-primera-fila.png). A radi 30, amb el gir aturat, es veuen el punt G, el primer revolt i el pas per Q₃. A les diapositives 5 i 6 seguim la mateixa fila del prisma. Comparem els vectors de les naus 1 i 5 i calculem els temps de la primera fins a la posició del pilot (1,10 s i 0,74 s).

Han passat les 234 proves de lògica i les 122 comprovacions gràfiques de Windows. Hem provat la inèrcia i la frenada a 30, 60 i 120 passos per segon, tant en les formacions com davant del cap. A l’assaig convé comprovar si el marge de 0,14 s permet apuntar amb comoditat després de frenar.
