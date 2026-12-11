# Notes per a la propera acta de Galaga 3D

**Grup 03 · Notes de l’11 de desembre per a la reunió del 14 de desembre de 2026**

## Estat que volem recollir a l’acta 10

Estimem l’avanç del projecte en un **95 %**. Ja tenim un MVP funcional. Podem passar d’una formació al corredor de meteorits, triar millores entre sectors i combatre el cap en òrbita. La feina que queda se centra en com respon la nau, què percebem des de la cabina i com ho expliquem a la memòria.

| Àmbit que encara volem polir | Avanç estimat | Què queda per ajustar |
| --- | ---: | --- |
| Vol | 95 % | Afinar el marge de la contrafrenada perquè sigui fàcil aturar-se davant d’una obertura sense arrencar de seguida cap a l’altre costat. |
| Cabina | 95 % | Ajustar la brillantor dels dos indicadors perquè sigui fàcil distingir quin propulsor empeny mentre continuem mirant endavant. |
| Radar | 95 % | Afinar la mida del cercle del blanc quan els punts d’una formació queden molt junts. |
| Documentació | 95 % | Lligar les captures d’acceleració i frenada amb els controls i completar les aportacions individuals a la memòria. |

## Què s’ha incorporat al joc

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
