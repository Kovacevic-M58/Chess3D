# 3D šah (Računarska grafika)

C++, OpenGL 3.3 core, GLFW, GLEW, GLM, stb_image.

## Pokretanje

- **Windows:** otvoriti `Chess3D.sln` u Visual Studio, izabrati x64 i pritisnuti F5.
- **macOS:** `brew install glfw glew glm cmake`, zatim
  `cmake -S . -B build && cmake --build build && cd build && ./Chess3D`

## Kontrole

| Taster | Akcija |
|---|---|
| W A S D | kretanje kroz sobu |
| Miš / točkić | pogled / zumiranje |
| Levi klik | izbor figure, pa klik na plavo polje za potez; izbor figure kod promocije; prekidač za lampu |
| N | nova partija |
| 1 / 2 | uključi / isključi testiranje dubine |
| 3 / 4 | uključi / isključi odstranjivanje naličja |
| Escape | izlaz |

Boje polja: žuto = gde gledamo, zeleno = izabrana figura, plavo = legalni potezi, crveno = kralj u šahu,
ljubičasto = poslednji potez. Na legalnom polju u koje gledamo vidi se providna kopija izabrane figure.

- **Kockica na stolu** je izvor svetlosti: bela kad je beli na potezu, plava kad je crni, crvena kad je šah.
- **Promocija:** iznad table se pojave dama, top, lovac i skakač. Klik na figuru je bira, a klik pored odustaje.
- **Prekidač za lampu** je na zidu pored vrata i radi sa manje od 2 metra.

## Šta je gde

| Fajl | Uloga |
|---|---|
| `Main.cpp` | prozor, kamera, tasteri, kolizija igrača, petlja sa 75 FPS |
| `Scene` | crtanje sobe, stola, table, figura i 2D slika |
| `Shapes` | temena: kocka, rotaciona tela, glava skakača |
| `Game` | izbor polja, potez, animacija i fizika |
| `ChessLogic` | pravila šaha |
| `Util` | učitavanje šejdera i tekstura |
| `phong.vert/frag` | Fongovo osvetljenje sa tri svetla |
| `overlay.vert/frag` | nišan i potpis |

## Kako radi

1. **Figure** su rotaciona tela (`createLathe`): profil (poluprečnik, visina) se okreće oko Y ose u 32 koraka.
   Normala je upravna na duž profila. Valjak je poseban slučaj, sa pravim profilom.
2. **Izbor polja** (`updateHover`): od kamere idemo po 5 mm duž `at` vektora dok tačka ne uđe u figuru
   (valjak) ili ne padne na površinu table. Koordinate tačke podeljene stranicom polja daju kolonu i red.
3. **Pojedena figura** (`launch`, `updateFlying`): kosi hitac. Iz `y = v*t - g*t*t/2` izračuna se početna brzina
   da figura za 0.8 s padne pored table. U svakom frejmu gravitacija menja brzinu, a brzina poziciju.
   Pri udaru u sto brzina menja smer i ostaje 35% (odskok).
4. **Prevrtanje kralja** (`drawPieces`): translacija ivice postolja u koordinatni početak, rotacija, translacija nazad.
5. **Odstranjivanje naličja** ne menja sliku jer su sva tela zatvorena, a trouglovi zadati suprotno od kazaljke na satu.
6. **deltaTime**: pomeraj = brzina * vreme frejma, pa kretanje ne zavisi od broja frejmova.
7. **Svetlo koje slabi** (`falloff` u `phong.frag`): jačina = 1 / (1 + falloff * rastojanje^2). Lampa i prozor imaju
   falloff 0 (ne slabe), a kockica 4, pa osvetljava samo okolinu. Boje se menjaju u `setLights`.
8. **Providna figura** (`drawGhost`): crta se poslednja, sa alfa 0.5 i uključenim `GL_BLEND`. Prvi prolaz upisuje samo
   dubinu, a drugi boju, da se kroz figuru ne bi videla njena zadnja strana.
9. **Prekidač** (`insideBox`): box collider, tj. provera da li je tačka na pravcu pogleda unutar kvadra.
