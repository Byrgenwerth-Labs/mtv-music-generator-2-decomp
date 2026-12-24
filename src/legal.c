// legal.c -- the legal screen: the licence and the credits of the artists, in the player's language

#include "common.h"

MENU *legalmenu = NULL;
void (*legaloldmode)() = NULL;
CELL *last_legal_cell = NULL;
int legalx;
int legaly;
int max_legal;
int legal_nr;
char Legal_Heading[15][20];
char the_legal_text[10000];
int legal_lines;
int legalpx;
int legalpy;
int legal_scroll;

/*
================
Legal_Canc

Goes back to the screen that the legal screen was opened from
================
*/
void Legal_Canc(void)
{
    SoundFXPlay(17);
    gamemode = legaloldmode;
    init_gravity_against_pointer();
    update_pointer_pos(legalpx, legalpy);
}

/*
================
legal_left

Shows the text before this one, or the last
================
*/
void legal_left(void)
{
    SoundFXPlay(15);
    legal_nr--;
    if (legal_nr < 0) {
        legal_nr = max_legal - 1;
    }
    legal_scroll = 0;
}

/*
================
legal_right

Shows the next text, or the first
================
*/
void legal_right(void)
{
    SoundFXPlay(15);
    legal_nr++;
    if (legal_nr >= max_legal) {
        legal_nr = 0;
    }
    legal_scroll = 0;
}

/*
================
Legal_Shortcut

Shows the text of the folder icon under the pointer
================
*/
void Legal_Shortcut(void)
{
    SoundFXPlay(15);
    legal_nr = (int) legalmenu->Present_cell->dataptr2;
    legal_scroll = 0;
}

/*
================
Draw_Legal_Icons

Draws a cell of the menu. Under the pointer, the hint is the heading of its text
================
*/
void Draw_Legal_Icons(MENU *menu, CELL *cell)
{
    int i;

    if (cell->dataptr1) {
        i = (int) cell->dataptr1;
        TexturedSpritePacket(FontTex, cell->x << 4, cell->y << 4, vitems[i].w << 4, vitems[i].h << 4, 128, 128, 128,
                vitems[i].x << 4, vitems[i].y << 4, (vitems[i].x + vitems[i].w) << 4, (vitems[i].y + vitems[i].h) << 4,
                250);
    }

    if (cell->x > pointer.posx) {
        return;
    }
    if (pointer.posx > cell->x + cell->w) {
        return;
    }
    if (cell->y > pointer.posy) {
        return;
    }
    if (pointer.posy > cell->y + cell->h) {
        return;
    }

    if (menu->focus == 0) {
        return;
    }

    if (cell->action == Legal_Canc) {
        strcpy(the_hint[0], Translate(41));
    } else {
        strcpy(the_hint[0], Legal_Heading[(int) cell->dataptr2]);
    }
}

/*
================
Draw_Legal_Text

Puts the current text together and draws it, scrolled by legal_scroll. Text 0 is the licence, the others are the artists
================
*/
void Draw_Legal_Text(void)
{
    // the text
    the_legal_text[0] = '\0';

    if (legal_nr == 0) {
        if (the_language == 0) {
            strcpy(the_legal_text, "\nLegal Information:\n\n");
            strcat(the_legal_text,
                    "You are entitled to a world-wide royalty free license to make, use, sell, distribute and publish any works that you create with MTV Music Generator™ 2 using any of the audio or video components that have been created for this product (except for components relating to the original licensed compositions by the credited artists) provided that any such works are clearly marked on the media or packaging as being created using MTV Music Generator™ 2 (displaying the MTV Music Generator™ 2 logo where physically/technically possible) and that you have posted to Codemasters notice of your intended use.\n\n");
            strcat(the_legal_text,
                    "This license does not include the right to use any recordings or components of MTV Music Generator™ 2 in any commercial music or video creation product. No license is granted in respect of the original licensed compositions by the credited artists or any component or sample within those tracks.\n\n");
            strcat(the_legal_text,
                    "Please note that the sampling feature of this product is designed for your own personal use - distributing or publishing songs using samples taken from commercial CDs, tapes, files or other storage media without the copyright owners consent is illegal. If you plan on trying to publish or copy your creations, we strongly advise that you only use the sampling feature to record copyright-free samples, such as those found on specially recorded sample CDs.");
        } else if (the_language == 1) {
            strcpy(the_legal_text, "\nInformations Légales:\n\n");
            strcat(the_legal_text,
                    "Vous recevez par la présente une licence internationale sans royalties vous permettant de composer, utiliser, vendre, distribuer et publier n'importe quelle œuvre que vous créerez à l'aide de MTV Music Generator™2 et de tous les composants audio ou vidéo qui ont été conçus pour ce produit (à l'exception des composants liés aux compositions originales déposées et appartenant à leurs artistes respectifs), à condition que ces œuvres soient clairement identifiées sur le support ou packaging comme ayant été créées à l'aide de MTV Music Generator™2 (logo MTV Music Generator™2 affiché quand physiquement ou techniquement possible) et que vous ayez fait part à Codemaster de vos intentions quant à l'utilisation de ces œuvres.\n\n");
            strcat(the_legal_text,
                    "Cette licence ne vous donne pas le droit d'utiliser les œuvres enregistrées sur MTV Music Generator™2 ou les composants contenus dans le logiciel dans le but de créer d'autres œuvres musicales ou vidéo de nature commerciale. Aucune licence ne vous est accordée quant aux compositions originales déposées et appartenant à leurs artistes respectifs ou tout composant ou sample contenu sur ces œuvres.\n\n");
            strcat(the_legal_text,
                    "Veuillez noter que la fonction d'échantillonneur a été conçue pour votre utilisation personnelle ; il est strictement interdit de distribuer ou de publier des morceaux comprenant des samples de CD, cassettes, fichiers ou tout autre support d'enregistrement de type commercial sans l'autorisation des détenteurs des droits d'auteur. Si vous avez l'intention de publier ou de copier vos compositions, nous vous conseillons de n'utiliser la fonction d'échantillonneur que pour enregistrer des samples n'étant pas soumis à des droits d'auteur, tels que ceux contenus sur des CD de samples enregistrés à cet effet.");
        } else if (the_language == 2) {
            strcpy(the_legal_text, "\nRechtsinformationen:\n\n");
            strcat(the_legal_text,
                    "Du erhältst eine weltweite tantiemenfreie Lizenz für Erstellung, Verwendung, Verkauf, Vertrieb und Veröffentlichung deiner mit MTV Music Generator™ 2 aus den für dieses Produkt entwickelten Audio- oder Videokomponenten erstellten Werke (mit Ausnahme der Komponenten, die sich auf die lizenzierten Originalkompositionen der genannten Künstler beziehen), sofern auf dem Medium oder der Verpackung dieser Werke auf deren Erstellung mit MTV Music Generator™ 2 hingewiesen wird (wo immer möglich unter Verwendung des MTV Music Generator™ 2 -Logos) und du Codemasters über deine Absichten in Kenntnis gesetzt hast.\n\n");
            strcat(the_legal_text,
                    "Diese Lizenz berechtigt dich nicht zur Verwendung jeglicher Aufnahmen oder Komponenten aus MTV Music Generator™ 2 in kommerziellen Produkten zur Musik- oder Videoerstellung. Die Lizenz erstreckt sich nicht auf die lizenzierten Originalkompositionen der genannten Künstler oder jegliche Komponenten und Samples dieser Titel.\n\n");
            strcat(the_legal_text,
                    "Bitte beachte, dass die Sampling-Funktion dieses Produkts ausschließlich für den Heimgebrauch konzipiert ist. Vertrieb oder Veröffentlichung von Songs mit Samples aus kommerziellen CDs, Bändern, Dateien oder sonstigen Speichermedien ohne die Erlaubnis der Urheberrechtsinhaber sind rechtswidrig.\n\n");
            strcat(the_legal_text,
                    "Falls du deine Schöpfungen veröffentlichen oder vervielfältigen möchtest, solltest du die Sampling-Funktion nur zur Aufnahme von nicht urheberrechtlich geschützten Samples verwenden, wie sie beispielsweise auf speziellen Sample-CDs zu finden sind.");
        } else if (the_language == 3) {
            strcpy(the_legal_text, "\nInformazioni Legali:\n\n");
            strcat(the_legal_text,
                    "È concessa una licenza senza diritti d'autore, valida in tutto il mondo, per creare, utilizzare, vendere, distribuire e pubblicare qualsiasi opera realizzata con MTV Music Generator™ 2 utilizzando qualsiasi componente audio o video creato per questo prodotto (eccetto i componenti relativi alle composizioni originali concesse in licenza da artisti accreditati), a condizione che venga chiaramente indicato sul supporto o sulla confezione che tali opere sono state realizzate con MTV Music Generator™ 2 (utilizzando anche il logo di MTV Music Generator™ 2 ove fisicamente/tecnicamente possibile) e che la casa produttrice venga avvertita dell'intenzione di avvalersi della licenza.\n\n");
            strcat(the_legal_text,
                    "La licenza non include il diritto di utilizzare registrazioni o componenti di MTV Music Generator™ 2 in prodotti per la creazione di musica o video a scopo commerciale. Non è concessa alcuna licenza relativa alle composizioni originali concesse in licenza da artisti accreditati o a qualsiasi componente o campionamento di tali brani.\n\n");
            strcat(the_legal_text,
                    "La funzione di campionamento è per uso personale; è vietata la distribuzione o la pubblicazione di brani utilizzando campionamenti tratti da CD, audiocassette, file o altri supporti di registrazione commerciali senza l'autorizzazione dei proprietari del copyright. Se intendi pubblicare o copiare le tue creazioni, ti consigliamo vivamente di utilizzare la funzione di campionamento per registrare campionamenti non protetti da copyright, come quelli presenti nei CD di campionamenti appositamente registrati.");
        } else if (the_language == 4) {
            strcpy(the_legal_text, "\nInformación legal:\n\n");
            strcat(the_legal_text,
                    "Tienes derecho a crear, usar, vender, distribuir y publicar cualquiera de las composiciones realizadas con MTV Music Generator™ 2 y los sonidos e imágenes proporcionados (a excepción de las obras registradas compuestas por los artistas que aparecen en la ficha técnica), siempre y cuando hagas constar en el soporte o en la caja de dichas composiciones que has utilizado MTV Music Generator™ 2. Deberás poner el logotipo de MTV Music Generator™ 2 donde física o técnicamente sea posible y en cualquier caso, tendrás que comunicárnoslo por escrito y con anterioridad.\n\n");
            strcat(the_legal_text,
                    "Esta licencia no permite la utilización de grabaciones ni otros componentes de MTV Music Generator™ 2 en producciones comerciales de música o vídeo y prohíbe, igualmente, el uso total o parcial de las composiciones originales registradas por los artistas que aparecen en la ficha técnica.\n\n");
            strcat(the_legal_text,
                    "La función de muestreo sólo puede utilizarse a título privado. La distribución o publicación de las canciones que incluyan muestras recogidas de CD, cintas, archivos u otros medios comercializados sin la autorización de los propietarios del Copyright están penadas por la ley. Si piensas publicar o copiar alguna de tus creaciones, te recomendamos que sólo utilices esta función para tomar muestras de discos sin Copyright (como los CD de muestras).");
        }
    } else if (legal_nr == 1) {
        strcpy(the_legal_text, "\nApollo 440\n\n");
        strcat(the_legal_text,
                "'Stop The Rock' performed by Apollo 440.  Produced by @440 at Apollo Control. Written by Noko / Hoxley / Gray / Gray. Published by Reverb Music Ltd. Licensed courtesy of Sony Music Entertainment (UK) Ltd.\n\n");
        strcat(the_legal_text, "www.apollo440.com");
    } else if (legal_nr == 2) {
        strcpy(the_legal_text, "\nBentley Rhythm Ace\n\n");
        strcat(the_legal_text,
                "'Feelings' performed by Bentley Rhythm Ace.  Composed by R.March / M.Stokes and published by Universal / Island Music Ltd. Licensed courtesy of EMI Records Ltd.\n\n");
        strcat(the_legal_text, "www.bentleyrhythmace.com\n\n");

        if (the_language == 0) {
            strcat(the_legal_text,
                    "Mike Stokes and Richard March, a.k.a. Bentley Rhythm Ace, are back following the tour de force that was Bentley's 'For Your Ears Only' album, recorded in the band's own B.R.A. Sounds studio in Birmingham. They might be the least pretentious characters in dance but behind the smiles Bentley Rhythm Ace are deadly serious about their music. As their 1998 mix album FSUK 3 proved, B.R.A. are completely fearless DJ's; it's as if they can throw anything into the mix and make it work - check out the Bentley's superb, brass-heavy remix of the Beastie Boys single, 'Alive'. Totally unique and completely ace, Bentley's maverick spirit courses through every single note - welcome back Bentley Rhythm Ace. It's going to be a great summer.");
        } else if (the_language == 1) {
            strcat(the_legal_text,
                    "Mike Stokes et Richard March, qui forment le groupe Bentley Rhythm Ace, sont de retour après le tour de force de l'album 'For Your Ears Only', enregistré dans le propre studio du groupe, B.R.A. Sounds, situé à Birmingham. Ce sont sûrement les artistes qui se prennent le moins au sérieux dans le monde de la Dance, mais malgré leur bonne humeur, les confrères de Bentley Rhythm Ace ne plaisantent pas quand il s'agit de leur musique. Comme l'a prouvé leur album mix de 1998, FSUK 3, les B.R.A. n'ont pas froid aux yeux : ils peuvent mettre ce qu'ils veulent dans leur mix et la sauce prend, comme le montre leur superbe remix à base de cuivres du single des Beastie Boys, 'Alive'. On retrouve le style génial et totalement original de Bentley dans toutes leurs productions. Nous sommes ravis du retour des Bentley Rhythm Ace… L'été sera chaud.");
        } else if (the_language == 2) {
            strcat(the_legal_text,
                    "Mike Stokes und Richard March, besser bekannt als Bentley Rhythm Ace, haben mit ihrem Album 'For Your Ears Only' in ihrem eigenen B.R.A. Sounds-Studio in Birmingham ein echtes Meisterwerk eingespielt. Die zugänglichsten Typen im Dance verbergen hinter ihrem freundlichen Lächeln eine echte Hingabe zu ihrer Musik. Schon ihr Mix-Album FSUK 3 aus dem Jahr 1998  bewies, dass B.R.A. als DJs keine Herausforderung scheuen: Was immer sie zusammenmischen klingt gut. Ein gutes Beispiel ist Bentleys hervorragender, bassiger Remix der Beastie Boys-Single 'Alive'. Unverwechselbar und einfach Ace: Bentleys ungezügelter Enthusiasmus schwingt in jeder Note mit. Bentley Rhythm Ace sind wieder da - jetzt kann der Sommer kommen.");
        } else if (the_language == 3) {
            strcat(the_legal_text,
                    "Mike Stokes e Richard March, ovvero i Bentley Rhythm Ace, ritornano dopo il tour de force dell'album 'For Your Ears Only', registrato nei loro studi B.R.A. Sounds di Birmingham. I Bentley Rhythm Ace possono senza dubbio essere considerati i protagonisti meno presuntuosi della scena dance, ma dietro i sorrisi prendono la loro musica molto sul serio. Come dimostrato dall'album di remix FSUK 3 del 1998, i B.R.A. non hanno paura di osare e sembrano in grado di realizzare remix di successo utilizzando qualsiasi elemento a loro disposizione: basti ascoltare il superbo remix denso di ottoni del singolo 'Alive' dei Beastie Boys. Assolutamente unico e insuperabile, lo spirito innovativo di questo gruppo pervade ogni singola nota dei loro pezzi. Bentornati, Bentley Rhythm Ace! Sarà una grande estate.");
        } else if (the_language == 4) {
            strcat(the_legal_text,
                    "Mike Stokes y Richard March, más conocidos como Bentley Rhythm Ace (BRA), han vuelto a la carga deleitándonos con un nuevo álbum en la línea del elaboradísimo 'For Your Ears Only', grabado en su propio estudio B.R.A. Sounds en Birmingham. Tal vez estemos ante los personajes menos pretenciosos de este mundillo, quienes a pesar de su fácil sonrisa son extremadamente serios con su trabajo. Como ya probaron en 1998 con su álbum de remezclas 'Future Sounds of the United Kingdom 3' (FSUK 3), estos DJ se atreven con todo. Lo que podría parecer en un principio una mezcla caótica cobra vida en sus manos. No te pierdas la increíble versión del 'Alive' de los Beastie Boys. El espíritu rocambolesco de este dúo único e incomparable se percibe en cada nota. Este verano, con la vuelta de Bentley Rhythm Ace te lo vas a pasar en grande.");
        }
    } else if (legal_nr == 3) {
        strcpy(the_legal_text, "\nCassandra Fox\n\n");
        strcat(the_legal_text, "'Give Me Your Love' written and performed by Cassandra Fox.\n\n");
        strcat(the_legal_text, "www.cassandrafox.com");
    } else if (legal_nr == 4) {
        strcpy(the_legal_text, "\nDano\n\n");
        strcat(the_legal_text,
                "'Playing Games' written and/or composed by Dano for Red Melon Records, San Francisco.\n\n");
        strcat(the_legal_text, "www.redmelon.com");
    } else if (legal_nr == 5) {
        strcpy(the_legal_text, "\nFunkmaster Flex\n\n");
        strcat(the_legal_text, "Funkmaster Flex appears courtesy of Franchise Records Inc.\n");
        strcat(the_legal_text,
                "'Come Over' performed by Funkmaster Flex.  Licensed courtesy of Franchise Records Inc.\n\n");
        strcat(the_legal_text, "www.funkmasterflex.com\n\n");

        if (the_language == 0) {
            strcat(the_legal_text,
                    "Bronx born Flex is well known in the hip-hop community thanks to his MTV show, 'Direct Effect'.  In addition to his TV show, he is a multiple gold recording artist, film personality, chart topping record producer and a top rated DJ in the #1 and #2 radio markets in the country (Hot 97 in New York and Power 106 in Los Angeles).  He is one of the most sought after and hottest DJ's on the urban scene and has worked with a bevy of top recording artists including: Erykah Badu, Busta Rhymes and Missy 'Misdemeanor' Elliot.  As founder and CEO of his own record label entitled Franchise Records and CEO of Franchise Marketing, he is an extremely accomplished player on the music scene and acts as manager to numerous DJ's.");
        } else if (the_language == 1) {
            strcat(the_legal_text,
                    "Flex, né dans le Bronx, est célèbre au sein de la communauté hip-hop pour son émission sur MTV, 'Direct Effect'.  Outre son émission, il a enregistré de multiples disques d'or, il a tourné dans des films et il a produit des tonnes de tubes. C'est l'un des meilleurs DJ des deux plus importantes stations de radio du pays (Hot 97 à New York et Power 106 à Los Angeles).  Il fait aussi partie des DJ les plus courus de la scène urbaine. Il a travaillé avec d'innombrables artistes prestigieux : Erykah Badu, Busta Rhymes et Missy 'Misdemeanor' Elliot, entre autres.  Il a créé et pris la direction de son propre label musical, Franchise Records, et il est aussi directeur de Franchise Marketing. Cet artiste confirmé sur la scène musicale est aussi l'agent de bon nombre de DJ.");
        } else if (the_language == 2) {
            strcat(the_legal_text,
                    "Flex kommt aus der Bronx und ist Hip-Hop-Fans als Moderator der MTV-Show 'Direct Effect' ein Begriff. Darüber hat er mit seinen Alben mehrmals Gold geholt, tritt in Filmen auf, steht mit seinen Produktionen in den obersten Positionen der Charts und belegt in den beiden Top-Radiomärkten der USA (Hot 97 in New York und Power 106 in Los Angeles) Spitzenplätze. Er gilt als einer der gefragtesten und besten DJs der Großstadt-Szene und hat unter anderem mit Interpreten wie Erykah Badu, Busta Rhymes und Missy 'Misdemeanor' Elliot zusammengearbeitet. Als Gründer und CEO seiner Plattenfirma Franchise Records und von Franchise Marketing hat er enormen Einfluss in der Musikszene und managt eine ganze Reihe von DJs.");
        } else if (the_language == 3) {
            strcat(the_legal_text,
                    "Nato nel Bronx, Flex è famoso nell'ambiente hip-hop soprattutto grazie a 'Direct Effect', lo show da lui condotto su MTV. Oltre a conduttore televisivo, Flex è anche artista vincitore di diversi dischi d'oro, attore, produttore di successo e popolarissimo DJ nelle due maggiori radio statunitensi (Hot 97 a New York e Power 106 a Los Angeles). È uno dei DJ più richiesti del momento e ha collaborato con un folto numero di artisti di successo, tra cui Erykah Badu, Busta Rhymes e Missy 'Misdemeanor' Elliot. In qualità di fondatore e direttore della propria etichetta discografica Franchise Records, nonché direttore di Franchise Marketing, Flex è senza dubbio una pedina fondamentale nella scena musicale odierna ed è inoltre manager di numerosi DJ.");
        } else if (the_language == 4) {
            strcat(the_legal_text,
                    "Este neoyorquino es muy conocido en el mundillo del hip-hop gracias a su programa en la MTV, 'Direct Effect'. Además de en televisión, también ha colaborado en el cine y ha recibido numerosos premios. Los discos que ha producido han alcanzado los mejores puestos de las listas, y la primera y segunda emisoras de los EE.UU. (Hot 97 en Nueva York y Power 106 en Los Angeles) le consideran uno de los mejores DJ. Se encuentra entre los DJ más solicitados y famosos del momento y ha trabajado con toda clase de artistas (Erykah Badu, Busta Rhymes o Missy 'Misdemeanor' Elliot, por nombrar unos pocos). Como fundador y director general de Franchise Records, su propia casa discográfica, y director general de Franchise Marketing, es una figura indispensable en la escena musical y patrocinador de innumerables DJ.");
        }
    } else if (legal_nr == 6) {
        strcpy(the_legal_text, "\nGorillaz\n\n");
        strcat(the_legal_text,
                "'Dub Dumb' as performed by Gorillaz with additional vocals from Sweetie Irie (P)2001.  Sweetie Irie appears courtesy of Middle Row Records. Published by EMI Music Publishing Ltd.  Licensed courtesy of EMI Records Ltd.\n\n");
        strcat(the_legal_text,
                "'Clint Eastwood' as performed by Gorillaz (P)2001.  Artwork by J.C. Hewlett & Zombie.  Production Company: Passion Pictures. Director: JC Hewlett. Animation Director: Peter Candeland. Executive Producers: Tom Astor and Andrew Ruhemann. Producer: Sophie Byrne. Produced by Dan The Automator / Gorillaz. Co-Produced by: Tom Girling and Jason Cox. Engineers: Tom Girling and Jason Cox. Pro-tools: Tom Girling. Rap: Del Tha Funky Homosapien. Del Tha Funky Homosapien appears courtesy of Hieroglyphics Imperium Recordings. Published by EMI Music Publishing Ltd.  Licensed courtesy of EMI Records Ltd\n\n");
        strcat(the_legal_text, "www.gorillaz.com\n\n");

        if (the_language == 0) {
            strcat(the_legal_text,
                    "The debut album 'Gorillaz', released by Parlophone Records on March 26, features 15 tracks including the band's debut release 'Tomorrow Comes Today' and the recent hit single 'Clint Eastwood'. CD formats are enhanced with a multimedia section featuring exclusive screensaver and unique hyperlink to previously locked regions of the Gorillaz website. The album is produced by Dan The Automator and Gorillaz with vocal contributions from Del Tha Funky Homosapien, Miho Hatori, Ibrahim Ferrer and Damon Albarn. The album artwork was designed by Jamie Hewlett.  Meanwhile coming up on www.gorillaz.com - First opportunity to hear album tracks ahead of release. Noodlefight: a game to download and share. Play audio and video from Clint Eastwood and Tomorrow Comes Today on the Jukebox. Hack into 2-D, Murdoc, Russel and Noodle's personal computers, chat to fans on message board and spray graffiti on the bathroom walls.");
        } else if (the_language == 1) {
            strcat(the_legal_text,
                    "'Gorillaz', un premier album sorti chez Parlophone Records le 26 mars, contient 15 morceaux, dont les plus connus sont le premier tube 'Tomorrow Comes Today' et le récent hit 'Clint Eastwood'. Le CD offre une section multimédia comprenant un économiseur d'écran exclusif et un lien hypertexte menant à des sections du site Web Gorillaz, dont l'accès était précédemment réservé. Del Tha Funky Homosapien, Miho Hatori, Ibrahim Ferrer et Damon Albarn ont offert leurs contributions vocales à l'album, produit par Dan The Automator et Gorillaz. La conception artistique est signée Jamie Hewlett. Sur www.gorillaz.com, vous pourrez bientôt écouter en exclusivité des morceaux inédits de l'album avant leur sortie. Noodlefight : un jeu à télécharger et à partager. Vous pouvez passer les clips de Clint Eastwood et Tomorrow Comes Today en visitant la section Jukebox. Entrez dans les ordinateurs personnels de 2-D, Murdoc, Russel et Noodle, participez à des forums de fans dans le tableau d'affichage et tagguez des graffiti sur les murs des toilettes.");
        } else if (the_language == 2) {
            strcat(the_legal_text,
                    "Das Debütalbum 'Gorillaz' kam am 26. März bei Parlophone Records heraus. Es enthält 15 Titel, darunter die erste Single der Band, 'Tomorrow Comes Today' und den jüngsten Hit 'Clint Eastwood'. Die Enhanced-CD bietet außer der Musik einen exklusiven Screensaver und einen einzigartigen Hyperlink zu bislang gesperrten Bereichen der Gorillaz-Website. Das Album wurde von Dan The Automator und Gorillaz produziert. Beiträge kommen von Del Tha Funky Homosapien, Miho Hatori, Ibrahim Ferrer und Damon Albarn. Das Cover-Design stammt von Jamie Hewlett.  Demnächst bei www.gorillaz.com - Albumtitel sind vor der Veröffentlichung zu hören. Noodlefight: Ein Spiel zum Herunterladen und Verteilen. Audio und Video aus Clint Eastwood und Tomorrow Comes Today auf der Jukebox. Hacks in die PCs von 2-D, Murdoc, Russel und Noodle, Chat mit Fans auf dem Message Board und Gelegenheit zu Graffiti auf den Klowänden.");
        } else if (the_language == 3) {
            strcat(the_legal_text,
                    "L'album di debutto 'Gorillaz', in uscita il 26 marzo su etichetta Parlophone Records, contiene 15 brani, tra cui il primo singolo 'Tomorrow Comes Today' e il recente hit 'Clint Eastwood'. Il CD comprende una sezione multimediale contenente un esclusivo salvaschermo e il collegamento ad aree fino ad ora inaccessibili del sito Web dei Gorillaz. L'album è stato prodotto da Dan The Automator e Gorillaz e vanta la partecipazione di Del Tha Funky Homosapien, Miho Hatori, Ibrahim Ferrer e Damon Albarn. La grafica dell'album è stata realizzata da Jamie Hewlett.  Accedendo al sito www.gorillaz.com, potrai ascoltare in anteprima alcuni brani dell'album, scaricare il gioco Noodlefight e visualizzare il video di Clint Eastwood e Tomorrow Comes Today utilizzando il Jukebox. Inoltre potrai accedere ai PC di 2-D, Murdoc, Russel e Noodle, comunicare con altri fan mediante la bacheca dei messaggi e realizzare graffiti sulle pareti del bagno.");
        } else if (the_language == 4) {
            strcat(the_legal_text,
                    "El álbum de presentación de 'Gorillaz', que Parlophone Records ha lanzado el 26 de marzo, consta de 15 canciones entre las que se incluye 'Tomorrow Comes Today' y su éxito más reciente, 'Clint Eastwood'. La versión en CD contiene un salvapantallas exclusivo y un hipervínculo a zonas de acceso restringido del sitio Web. La producción recae Dan The Automator y Gorillaz, y en el disco también escucharás las voces de Del Tha Funky Homosapien, Miho Hatori, Ibrahim Ferrer y Damon Albarn. El diseño gráfico del disco es obra de Jamie Hewlett.  ¿Por qué no visitas www.gorillaz.com para escuchar esta maravilla hasta que caiga en tus manos? Además podrás disfrutar de Noodle, un juego para descargar y compartir, reproducir el vídeo de 'Clint Eastwood' y 'Tomorrow Comes Today', introducirte en los ordenadores de 2-D, Murdoc, Russel y Noodle, conversar con otros aficionados en la sección de message board y pintar graffitis en las paredes de un cuarto de baño.");
        }
    } else if (legal_nr == 7) {
        strcpy(the_legal_text, "\nHalo & Dano\n\n");
        strcat(the_legal_text,
                "'Show You Dub' written and/or composed by Halo and Dano for Red Melon Records, San Francisco.\n\n");
        strcat(the_legal_text, "www.redmelon.com");
    } else if (legal_nr == 8) {
        strcpy(the_legal_text, "\nPhotek\n\n");
        strcat(the_legal_text,
                "'Nova' performed by Photek.  Composed by R.Parkes and published by Universal / MCA Music Ltd. Licensed courtesy of Virgin Records Ltd.");
    } else if (legal_nr == 9) {
        strcpy(the_legal_text, "\nRoni Size\n\n");
        strcat(the_legal_text, "'Jazz 2' performed by Roni Size - Reprazent\n");
        strcat(the_legal_text,
                "Written by Southey / Williams. Composed by R.Size / Suv and published by Universal / MCA Music Ltd / Reverb Music Ltd. Courtesy of Talkin Loud/Mercury Records Limited (London)\n");
        strcat(the_legal_text,
                "Licensed by kind permission from The Film & TV Licensing Division, part of the Universal Music Group.\n\n");
        strcat(the_legal_text, "www.ronisize.com\n\n");

        if (the_language == 0) {
            strcat(the_legal_text,
                    "Roni Size\n\nFrom his training ground in the Basement Project, Roni has been on a mission to break new ground musically.  Forming 'Full Circle' with Krust in Bristol started a chain of events which culminated in the formation of Reprazent and the worldwide success of the 'New Forms' and 'In The Mode' albums.\n\n");
            strcat(the_legal_text,
                    "Suv\n\nSuv has contributed some of the more unique tracks such as Beatbox and New Forms, as well as putting out his own tunes on Full Circle, including Parklands / Dark Angel. Suv has been working with vocalist Virginia on the 'Reel Time' album project");
        } else if (the_language == 1) {
            strcat(the_legal_text,
                    "Roni Size\n\nDepuis ses débuts dans le groupe Basement Project, Roni s'est donné pour mission de repousser les barrières musicales.  Il a créé 'Full Circle' avec Krust à Bristol, ce qui a finalement mené à la formation de Reprazent et au succès international des albums 'New Forms' et 'In The Mode'.\n\n");
            strcat(the_legal_text,
                    "Suv\n\nSuv a contribué aux morceaux les plus originaux, notamment Beatbox et New Forms, et il a inclus ses créations originales dans Full Circle, notamment Parklands / Dark angel. Suv a travaillé avec la chanteuse Virginia sur le projet d'album 'Reel Time'.");
        } else if (the_language == 2) {
            strcat(the_legal_text,
                    "Roni Size\n\nMit dem Basement Project als Hintergrund ist Roni ganz bewusst ein musikalischer Bahnbrecher. Die Gründung von 'Full Circle' mit Krust in Bristol löste eine Kettenreaktion aus, die mit Reprazent und dem weltweiten Erfolg der Alben 'New Forms' und 'In The Mode' ihren Höhepunkt erreichte.\n\n");
            strcat(the_legal_text,
                    "Suv\n\nSuv hat zu so ungewöhnlichen Titeln wie Beatbox und New Forms beigetragen. Seine eigenen Kompositionen erschienen auf Full Circle, darunter Parklands / Dark Angel. Suv hat mit Sängerin Virginia am Albumprojekt 'Reel Time' zusammengearbeitet.");
        } else if (the_language == 3) {
            strcat(the_legal_text,
                    "Roni Size\n\nSin dagli inizi con il Basement Project, Roni si è dimostrato deciso a rivoluzionare la scena musicale. La formazione dei 'Full Circle', avvenuta a Bristol con Krust, ha dato il via ad una catena di importanti eventi, culminati nella nascita dei Reprazent e nel successo internazionale degli album 'New Forms' e 'In The Mode'.\n\n");
            strcat(the_legal_text,
                    "Suv\n\nSuv ha contribuito alla realizzazione degli originali brani Beatbox e New Forms, oltre ad aver scritto alcuni pezzi di Full Circle, tra cui Parklands / Dark Angel. Suv ha inoltre collaborato con la vocalist Virginia per l'album 'Reel Time'.");
        } else if (the_language == 4) {
            strcat(the_legal_text,
                    "Roni Size\n\nDesde sus inicios, Roni se ha propuesto revolucionar el mundo de la música. En Bristol formó junto a Krust 'Full Circle', que daría lugar más tarde a Reprazent, cuyos álbumes 'New Forms' y 'In The Mode' fueron un exitazo en todo el mundo.\n\n");
            strcat(the_legal_text,
                    "Suv\n\nSuv, que también había colaborado en varios títulos de 'Full Circle' (Parklands y Dark Angel, por ejemplo), ha puesto su granito de arena en canciones inolvidables como Beatbox y New Forms. Suv ha trabajado también con la cantante Virginia en el álbum 'Reel Time'.");
        }
    } else if (legal_nr == 10) {
        strcpy(the_legal_text, "\nTony Hewitt\n\n");
        strcat(the_legal_text,
                "'Flow' written and/or composed by Tony and Greg Sankovic for Red Melon Records, San Francisco.\n\n");
        strcat(the_legal_text, "www.redmelon.com");
    } else if (legal_nr == 11) {
        strcpy(the_legal_text, "\nZombie Nation\n\n");
        strcat(the_legal_text,
                "'Inside The Speaker' performed by Zombie Nation.  Composed by F.Senfter and published by Universal Music Publishing Ltd. Licensed courtesy of Gigolo Records Ltd.\n\n");
        strcat(the_legal_text, "www.zombienation.com\n\n");

        if (the_language == 0) {
            strcat(the_legal_text,
                    "'Kernkraft 400' was the attempt to re-educate a whole generation and make them do the Zombie Dance. Zombie Nation is ruled by Gnork Zomb, who appears in publicity under the commercially bearable synonym Splank! There are people who assert that he is also involved in throwing the legendary illegal parties called Instant in Munich, whereas others claim that he only makes up these stories to be able to open his own butcher's business one day. Watch out: Zombie-city is not far, or do we live inside Zombie Nation already?");
        } else if (the_language == 1) {
            strcat(the_legal_text,
                    "L'objectif de 'Kernkraft 400' était de rééduquer toute une génération pour la faire bouger au rythme de la Zombie Dance. La Zombie Nation est dirigée par Gnork Zomb, qui, pour des raisons de promotion, se baptise d'un nom plus vendeur : Splank ! D'aucuns affirment qu'il est aussi responsable de l'organisation des légendaires soirées illégales appelées Instant in Munich, mais d'autres assurent qu'il invente ces histoires juste pour pouvoir ouvrir un jour sa propre boucherie. Attention : Zombie-city n'est pas loin, ou est-ce que l'on vit déjà dans la Zombie Nation?");
        } else if (the_language == 2) {
            strcat(the_legal_text,
                    "'Kernkraft 400' sollte einer ganzen Generation die wunderbare Welt des Zombie Dance eröffnen. Herrscher der Zombie Nation ist Gnork Zomb, der allerdings in der Öffentlichkeit den kommerzträchtigeren Namen Splank verwendet. Gerüchten zufolge ist er auch der Organisator der legendären illegalen Instant-Partys in München, doch aus anderen Quellen verlautet, er erfände diese Geschichten bloß, um eines Tages seine eigene Metzgerei zu eröffnen. Vorsicht: Zombie-City ist nicht weit! Oder leben wir schon in der Zombie Nation?");
        } else if (the_language == 3) {
            strcat(the_legal_text,
                    "'Kernkraft 400' ha rieducato un'intera generazione al culto della Zombie Dance. A capo di Zombie Nation c'è Gnork Zomb, conosciuto anche con il più commerciale pseudonimo di Splank! Alcuni sostengono che Gnork Zomb partecipi all'organizzazione delle leggendarie e illegali feste Instant di Munich, mentre altri affermano che sia lui stesso a diffondere queste notizie nell'attesa di aprire, un giorno, una macelleria. Comunque stiano le cose, Zombie-city non è poi così lontana, anzi… viviamo forse già in una Zombie Nation?");
        } else if (the_language == 4) {
            strcat(the_legal_text,
                    "'Kernkraft 400' nació con la intención de reconvertir a toda una generación al Zombie Dance. Zombie Nation está liderado por Gnork Zomb, más conocido entre los medios publicitarios por Splank! Algunos le atribuyen la participación en las legendarias fiestas ilegales celebradas en Munich, aunque también se rumorea que estas historias son meras invenciones propias para sacar tajada más adelante. Abre los ojos: que una ciudad esté habitada por muertos vivientes no es una idea tan descabellada, puede que ya estés viviendo en una.");
        }
    } else if (legal_nr == 12) {
        strcpy(the_legal_text, "\nDavid Morales\n\n");
        strcat(the_legal_text,
                "David Morales appears courtesy of DefMix Productions.\n\n");

        if (the_language == 0) {
            strcat(the_legal_text,
                    "DJ, remixer, producer and co-owner of DefMix Productions, David Morales hails from the streets of Brooklyn which influences his unique style in the DJ booth as well as the studio. David spins weekly on his own mix show 'Morales At Midnight' with New York's #1 Dance Radio Station WKTU. His production and remixing skills have kept him in great demand with top recording artists including Mariah Carey, Backstreet Boys, Sasha, Enrique Iglesias, Michael Jackson, Basement Jaxx, Janet Jackson, Jamiroquai, and The Spice Girls. In 1998 David Morales received a Grammy Award for 'Remixer of The Year'. David's first release on 'Definity Records' was The Face, 'Needin' U' which soared to #1 on the Billboard Dance chart and topped the MTV Europe Dance Chart.  His remix and 2001 vocal version of 'Needin' U' featuring Juliet Roberts has been a chart topper all over the world. He is currently producing Lisa Stansfield and writing for several others, whilst completing his mix CD for the upcoming 'DefMix' box set. David's first love is still being behind the turntables and packing dance floors around the world!");
        } else if (the_language == 1) {
            strcat(the_legal_text,
                    "DJ, as du remix, producteur et codirecteur de Def Mix Productions, David Morales a grandi dans les rues de Brooklyn qui ont influencé son style très personnel de DJ, live ou en studio. Une fois par semaine, David est au mixage dans sa propre émission 'Morales At Midnight' sur la plus importante station de radio new-yorkaise de Dance, WKTU. La qualité de ses productions et de ses remix est telle que les artistes les plus cotés se l'arrachent, notamment Mariah Carey, Backstreet Boys, Sasha, Enrique Iglesias, Michael Jackson, Basement Jaxx, Janet Jackson, Jamiroquai, et les Spice Girls. En 1998, David Morales a reçu le Grammy du 'Remix de l'année'. Le premier morceau de David sur 'Definity Records' était The Face, 'Needin' U' qui a été N°1 à tous les hit parades de Dance, y compris le MTV Europe Dance Chart.  Sa version remix et vocale de 'Needin' U', interprétée par Juliet Roberts, est devenue N°1 mondial en 2001. Il produit actuellement Lisa Stansfield et compose pour beaucoup d'autres artistes. En outre, il met la touche finale à son nouveau CD 'Def Mix'. Mais David revient toujours à ses premières amours : être derrière les platines et remplir les pistes de danse du monde entier!");
        } else if (the_language == 2) {
            strcat(the_legal_text,
                    "David Morales, DJ, Remixer, Produzent und Mitinhaber von Def Mix Productions, bringt seine unverkennbaren Brooklyner Wurzeln in alle Elemente seiner Arbeit ein. David hat seine eigene Mix-Show, 'Morales At Midnight', beim New Yorker Radiosender WKTU. Als Produzent und Remixer ist er bei Größen wie Mariah Carey, Backstreet Boys, Sasha, Enrique Iglesias, Michael Jackson, Basement Jaxx, Janet Jackson, Jamiroquai und den Spice Girls enorm gefragt. 1998 erhielt er einen Grammy Award in der Kategorie 'Remixer des Jahres'. Davids erste Produktion für 'Definity Records' war der Titel 'Needin' U' von The Face, der zur Nummer 1 der Billboard Dance Chart und der MTV Europe Dance Chart wurde. Auch der Remix als 2001-Version von 'Needin' U' mit Juliet Roberts hat die Charts in aller Welt gestürmt. Er arbeitet derzeit als Produzent für Lisa Stansfield, schreibt Titel für eine Reihe anderer Interpreten und beendet demnächst seine Mix-CD für das 'Def Mix'-Boxset. Am liebsten steht David aber immer noch hinter den Plattenspielern und bringt überall die Tanzflächen zum Kochen!");
        } else if (the_language == 3) {
            strcat(the_legal_text,
                    "DJ, remixer, produttore e co-proprietario della Def Mix Productions, David Morales viene dalle strade di Brooklyn, che continuano a influenzare il suo originalissimo stile di DJ e musicista. Ogni settimana David conduce 'Morales At Midnight', uno show di remix  su WKTU, la principale radio dance di New York. Le sue grandi doti di produttore e remixer lo hanno reso richiestissimo da artisti del calibro di Mariah Carey, Backstreet Boys, Sasha, Enrique Iglesias, Michael Jackson, Basement Jaxx, Janet Jackson, Jamiroquai e le Spice Girls. Nel 1998 David Morales ha inoltre ricevuto un Grammy Award per 'Remixer dell'anno'. La sua prima uscita con la 'Definity Records' è stata The Face, 'Needin' U', che ha raggiunto il primo posto delle classifiche dance di Billboard e di MTV Europe. Nel 2001, il remix  e la versione vocale di 'Needin' U' con la partecipazione di Juliet Roberts hanno scalato le classifiche di tutto il mondo. Attualmente sta producendo Lisa Stansfield e scrivendo per diversi altri artisti, nonché completando il suo CD di remix per l'imminente cofanetto 'Def Mix'. Tuttavia, la più grande passione di David Morales rimane quella di riempire le piste di tutto il mondo lavorando dietro i piatti!");
        } else if (the_language == 4) {
            strcat(the_legal_text,
                    "DJ, remezclador, productor y copropietario del sello Def Mix Productions, David Morales, hace gala de un estilo único en el que las influencias de su Brooklyn natal son palpables tanto en la cabina de DJ como en el estudio. David pincha cada semana en su propio programa de radio, Morales At Midnight, en la emisora número uno de baile en Nueva York, WKTU. Debido a su talento en la mesa de mezclas y en producción ha trabajado para estrellas de la talla de Mariah Carey, Backstreet Boys, Sasha, Enrique Iglesias, Michael Jackson, Basement Jaxx, Janet Jackson, Jamiroquai y Spice Girls. En 1998 David Morales fue galardonado con el Grammy al 'Mejor remezclador del año'. En su primer título con 'Definity Records', The Face, 'Needin' U' alcanzó el número uno en la lista de éxitos de EE.UU. y en la lista europea de baile de la MTV. La remezcla y nueva versión de 'Needin' U' interpretada por Juliet Roberts en 2001 se ha colocado en los primeros puestos en todo el mundo. Actualmente, está trabajando con Lisa Stansfield y componiendo para muchos otros, mientras termina sus nuevos CD de mezclas para su productora Def Mix. No obstante, la afición principal de David sigue siendo estar tras los platos y abarrotar las pistas de baile de todo el mundo con su música.");
        }
    }

    SetScissor(TRACK_LEFT, legaly + 12, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP + TRACK_HEIGHT);

    // black letters on the light skins
    FontColour(&mainfont, 128, 128, 128);
    if (currSkin == 5) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 1) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 0) {
        FontColour(&mainfont, 0, 0, 0);
    }
    if (currSkin == 9) {
        FontColour(&mainfont, 0, 0, 0);
    }
    legal_lines =
            FontWordWrap(&mainfont, the_legal_text, TRACK_LEFT + 20, legaly + 12, TRACK_LEFT + TRACK_WIDTH - 20,
            TRACK_TOP + TRACK_HEIGHT, 300, 1.0f, 0, 13, legal_scroll);
}

/*
================
highlight_legal_folder

Gives the current text's cell the icon of an open folder and the others that of a closed one
guess: 65 is the open folder
================
*/
void highlight_legal_folder(void)
{
    int i;
    int j;
    CELL *the_cell;

    j = legal_nr;

    i = 0;
    the_cell = legalmenu->cell;
    while (the_cell) {
        if (i == j) {
            the_cell->dataptr1 = (void *) 65;
        } else {
            the_cell->dataptr1 = (void *) 66;
        }
        if (the_cell == last_legal_cell) {
            break;
        }
        the_cell = the_cell->nextcell;
        i++;
    }
}

/*
================
Draw_Legal_Header

Draws the bar with the title and an arrow at each end
================
*/
void Draw_Legal_Header(void)
{
    FontColour(&mainfont, 128, 128, 128);
    RectPacketShaded(TRACK_LEFT << 4, (TRACK_TOP - 12) << 4, (TRACK_LEFT + TRACK_WIDTH) << 4, TRACK_TOP << 4, 20, 0, 0,
            0, 0, 0, 0, 127, 127);
    FontCentre(&mainfont, Translate(432), TRACK_LEFT, TRACK_LEFT + TRACK_WIDTH, TRACK_TOP - 14, 50, 1.0f, 0);

    TexturedSpritePacket(FontTex, (TRACK_LEFT + 5) << 4, (TRACK_TOP - 10) << 4, 192, 96, 255, 255, 0,
            vitems[156].x << 4, vitems[156].y << 4, (vitems[156].x + vitems[156].w) << 4,
            (vitems[156].y + vitems[156].h) << 4, 250);
    TexturedSpritePacket(FontTex, (TRACK_LEFT + TRACK_WIDTH - 17) << 4, (TRACK_TOP - 10) << 4, 192, 96, 255, 255, 0,
            (vitems[156].x + vitems[156].w) << 4, vitems[156].y << 4, vitems[156].x << 4,
            (vitems[156].y + vitems[156].h) << 4, 250);
}

/*
================
legal_loop

The legal screen, once a frame
================
*/
void legal_loop(void)
{
    process_menu(legalmenu, 1, &paddata);
    if (gamemode != legal_loop) {
        return;
    }

    Draw_Screen();
    pad_icons(TRACK_LEFT, TRACK_TOP, TRACK_WIDTH);
    if (legaly > TRACK_TOP) {
        pad_icons(TRACK_LEFT, legaly, TRACK_WIDTH);
    }
    highlight_legal_folder();
    Draw_Legal_Header();
    Draw_Track_Border();
    update_pointer();

    Draw_Legal_Text();

    if (paddata.ONPADLleft) {
        legal_left();
    } else if (paddata.ONPADLright) {
        legal_right();
    }

    if (paddata.PADLup) {
        legal_scroll -= 3;
    } else if (paddata.PADLdown) {
        legal_scroll += 3;
    }
    legal_scroll = MAX(0, legal_scroll);
    legal_scroll = MIN((legal_lines - 1) * 13, legal_scroll);
}

/*
================
init_legal

Opens the legal screen: one folder icon for each text, a cancel icon and the two arrows
================
*/
void init_legal(void)
{
    int idx;
    int i;
    CELL *jumpto;

    last_legal_cell = NULL;
    legal_nr = 0;
    legal_scroll = 0;
    legalpx = pointer.posx;
    legalpy = pointer.posy;

    // BUG: there are 13 texts, so the last one, David Morales, is never shown
    max_legal = 12;

    if (the_language == 0) {
        strcpy(Legal_Heading[0], "Legal Information");
    }
    if (the_language == 1) {
        strcpy(Legal_Heading[0], "Informations Légales");
    }
    if (the_language == 2) {
        strcpy(Legal_Heading[0], "Rechtsinformationen");
    }
    if (the_language == 3) {
        strcpy(Legal_Heading[0], "Informazioni Legali");
    }
    if (the_language == 4) {
        strcpy(Legal_Heading[0], "Información legal");
    }
    strcpy(Legal_Heading[1], "Apollo 440");
    strcpy(Legal_Heading[2], "Bentley Rhythm Ace");
    strcpy(Legal_Heading[3], "Cassandra Fox");
    strcpy(Legal_Heading[4], "Dano");
    strcpy(Legal_Heading[5], "Funkmaster Flex");
    strcpy(Legal_Heading[6], "Gorillaz");
    strcpy(Legal_Heading[7], "Halo & Dano");
    strcpy(Legal_Heading[8], "Photek");
    strcpy(Legal_Heading[9], "Roni Size");
    strcpy(Legal_Heading[10], "Tony Hewitt");
    strcpy(Legal_Heading[11], "Zombie Nation");
    strcpy(Legal_Heading[12], "David Morales");

    if (legalmenu) {
        menu_finish(legalmenu);
    }
    legalmenu =
            create_menu("Legal Menu", 1, 1, 1, 0, 0, Null_fnc, Null_fnc, Legal_Canc, Null_fnc, Null_fnc, Null_fnc,
            Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, Null_fnc, 0, 0, 0,
            640, 0, 256, 0, 0, 0);
    legalmenu->min_mvy = 0;
    legalmenu->max_mvy = 0;
    legalmenu->min_mvx = 0;
    legalmenu->max_mvx = 0;

    legalx = TRACK_LEFT;
    legaly = TRACK_TOP;
    for (i = 0; i < max_legal; i++) {
        idx = 66;
        last_legal_cell =
                addcell(legalmenu, Legal_Shortcut, 0, vitems[idx].w, vitems[idx].h, legalx, legaly, (void *) idx,
                (void *) i, 4, Draw_Legal_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
        update_icon_pos(&legalx, &legaly);
    }
    idx = 46;
    jumpto =
            addcell(legalmenu, Legal_Canc, 0, vitems[idx].w, vitems[idx].h, legalx, legaly, (void *) idx, NULL, 4,
            Draw_Legal_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    addcell(legalmenu, legal_left, 0, 24, 12, TRACK_LEFT, TRACK_TOP - 12, NULL, NULL, 4, Draw_Legal_Icons, NULL, NULL,
            NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);
    addcell(legalmenu, legal_right, 0, 24, 12, TRACK_LEFT + TRACK_WIDTH - 24, TRACK_TOP - 12, NULL, NULL, 4,
            Draw_Legal_Icons, NULL, NULL, NULL, NULL, 128, 128, 128, 1, 0, 2, NULL);

    legaloldmode = gamemode;
    gamemode = legal_loop;
    init_gravity_against_pointer();
    update_pointer_pos(jumpto->x + (jumpto->w / 2), jumpto->y + (jumpto->h / 2));
}
