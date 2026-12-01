# Plan de Révision Express — Démo & Soutenance (Sans Maths Compliquées)

Ce plan est conçu pour te permettre d'expliquer **clairement et avec assurance** les deux points clés de ta soutenance, **sans avoir besoin de maîtriser des maths avancées** :
1. **L'enveloppe convexe incrémentale 3D**
2. **Le cas des triangles coplanaires de l'enveloppe convexe (Delaunay + flipping)**

---

## Le principe d'or pour la soutenance

Tu n'as **pas** besoin de réciter des formules par cœur. Le jury veut vérifier que tu comprends **l'idée visuelle** et que tu sais **montrer où chaque étape se passe dans ton code**.

Retiens simplement **2 métaphores visuelles** :
- **Enveloppe convexe 3D** = *« J'emballe mon nuage de points dans du film plastique tendu. À chaque nouveau point à l'extérieur, je découpe les triangles qu'il "voit" et je referme le trou avec un cône de nouveaux triangles pointant vers lui. »*
- **Cas coplanaire (Delaunay)** = *« Quand 4 points sont sur le même mur plat (comme la face d'un cube), il y a 2 façons de couper le carré en 2 triangles. Je choisis la diagonale qui évite les triangles tout fins, en testant si le 4e point est dans le cercle circonscrit du triangle voisin. »*

---

## Plan de révision en 4 sessions courtes (~1h30 au total)

### Session 1 (20 min) — Lire uniquement les 7 pages utiles du cours
Ne relis pas les 42 pages ! Concentre-toi uniquement sur les schémas de ces pages :

| À lire | Ce qu'il faut retenir (en 1 phrase) |
|---|---|
| **Cours 2, p. 9** | Relation d'Euler : $V - E + F = 2$ (toujours vrai sur une enveloppe fermée en 3D). |
| **Cours 2, p. 16** | La structure de données : une **arête** connaît ses 2 sommets (`s1, s2`) et ses 2 triangles voisins (`fg, fd`). |
| **Cours 3, p. 22-23** | Les 3 couleurs : **Bleu** (vu par le nouveau point = à supprimer), **Rouge** (caché = à garder), **Violet** (la frontière / l'horizon entre les deux). |
| **Cours 3, p. 24-25** | Les schémas de **duplication** : chaque sommet violet devient une nouvelle arête vers le nouveau point ; chaque arête violette devient un nouveau triangle. |
| **Cours 4, p. 30** | Le schéma du **flipping** en bas de page : on inverse la diagonale d'un losange/quadrilatère quand le cercle circonscrit contient le 4e point. |

---

### Session 2 (25 min) — Faire le lien entre le cours et ton code (sans tout lire)

Ouvre ces 3 fichiers et repère **uniquement** les blocs ci-dessous pour pouvoir les montrer à l'écran si le jury demande.

#### Partie 1 : Enveloppe convexe incrémentale 3D
1. **`include/MiniGameEngine/Math/ConvexHull3D.h`**
   - `HullEdge` (`s1, s2, fg, fd`) et `HullFace` (`v[3], e[3]`) : *« C'est le graphe d'incidence du Cours 2 p. 16. »*
2. **`src/Math/ConvexHull3D.cpp`**
   - `InitTetrahedron` : *« On commence par 4 points non alignés qui forment une pyramide (tétraèdre $\mathcal{C}_4$). On vérifie que toutes les faces regardent vers l'extérieur. »*
   - `AddPoint(int p)` — retiens les **4 blocs numérotés** dans les commentaires :
     1. **Marquage des faces** : `Orient3D(...) > 0` $\implies$ **Bleu** (le point voit la face), sinon **Rouge**. Si aucune face n'est bleue, le point est déjà dedans $\implies$ `return`.
     2. **Marquage des arêtes et sommets** : Rouge+Rouge = **Rouge**, Bleu+Bleu = **Bleu**, Rouge+Bleu = **Violet** (l'horizon).
     3. **Suppression des bleus** : on désactive (`alive = false`) tout ce qui est bleu.
     4. **Duplication $\mathcal{V} \to \mathcal{V}'$ et reconnexion** :
        - Chaque **sommet violet** $\to$ crée une nouvelle arête `[sommet, p]` stockée dans `dupEdge[v]`.
        - Chaque **arête violette** $\to$ crée un nouveau triangle `(u, v, p)` et reconnecte `fg`/`fd` en temps constant grâce à `dupEdge`.

> **Comment expliquer `Orient3D` sans maths ?**
> *« `Orient3D(A, B, C, P)` me dit simplement de quel côté du triangle `ABC` se trouve le point `P` : positif = devant (visible), négatif = derrière (à l'intérieur), zéro = pile dans le même plan (coplanaire). »*

#### Partie 2 : Cas des triangles coplanaires (dans `src/Math/ConvexHull3D.cpp`)
3. **`src/Math/ConvexHull3D.cpp`** (fonctions en haut et en bas du fichier)
   - `ApplyCoplanarDelaunayFlips` (appelée par `ConvexHull3D::Compute`) :
     - Étape 1 : on construit d'abord l'enveloppe convexe (`ConvexHull3D::BuildMesh`).
     - Étape 2 : on met toutes les arêtes dans une file `Ac` (**Cours 4 p. 30**).
     - Étape 3 : tant que `Ac` n'est pas vide, on teste si l'arête doit être inversée (`ShouldFlip`). Si oui, on fait `mesh.FlipEdge(e)` et on remet les 4 arêtes autour du quadrilatère dans `Ac`.
   - `ShouldFlip` — retiens les **3 cas** dans les commentaires :
     1. **Cas 1 (Triangle dégénéré)** : 3 points alignés (aire nulle). On flippe sa plus longue arête pour découper proprement le triangle voisin.
     2. **Cas 2 (Triangles non coplanaires)** : `|Orient3D| > eps` $\implies$ ils forment un angle en 3D, ils respectent **déjà** Delaunay et les flipper casserait la convexité $\implies$ on ne touche pas.
     3. **Cas 3 (Triangles coplanaires)** : ils sont sur le même plan plat $\implies$ on appelle `InCircumcircle2D`.
   - `InCircumcircle2D` :
     - *« Comme le plan peut être penché en 3D, on crée deux axes perpendiculaires `(u, v)` posés à plat sur le triangle pour se ramener en 2D sans déformer les cercles. Ensuite on calcule le centre `O` et le rayon `r` du cercle circonscrit (formule du Cours 2 p. 13) et on vérifie si la distance de `D` à `O` est plus petite que `r` (puissance négative, Cours 4 p. 28). Si oui, on flippe l'arête. »*

---

### Session 3 (25 min) — Répéter la démo live (Script minute par minute)

Lance `MiniGameEngine.exe` et répète cet enchaînement **3 fois à voix haute** :

1. **Introduction (30 sec)** — Distribution `Solid Sphere`, Mode `Convex Hull 3D [1]`
   - Fais tourner la caméra à la souris (clic gauche).
   - Montre la ligne `Hull: V=... E=... F=... (Euler OK)` : *« Le graphe d'incidence respecte bien la relation d'Euler $V - E + F = 2$. »*
   - Décoche `Double-Sided Lighting` puis coche-le : *« Les faces mal orientées apparaîtraient en rouge foncé : ici toutes les faces extérieures sont bien orientées dans le sens trigonométrique. »*
   - Montre la texture en damier et l'éclairage (`Texture` on/off).

2. **Montrer le côté incrémental (30 sec)**
   - Appuie 2 ou 3 fois sur **`A`** (ajoute un point aléatoire) puis **`Backspace`** (retire le dernier point).
   - Dis : *« À chaque ajout de point à l'extérieur, l'algorithme marque les faces visibles en bleu, les supprime, duplique la bordure violette et reconnecte les nouveaux triangles au point ajouté. »*

3. **Transition vers les flips sur un nuage non coplanaire (20 sec)**
   - Vérifie que `Delaunay Flips (coplanar)` est coché et montre `Coplanar flips: 0` : *« Sur une sphère aléatoire, il n'y a aucun point coplanaire : l'enveloppe convexe a déjà la propriété de Delaunay, donc 0 flip nécessaire. »*

4. **Le moment clé : Cas coplanaire (1 min)**
   - Change la distribution en **`Coplanar Cube`** puis clique **`Regenerate [G]`**.
   - Coche et décoche **`Delaunay Flips (coplanar)`** plusieurs fois en regardant les faces plates du cube !
   - Montre que les diagonales sur les faces plates changent et que le compteur affiche **`Coplanar flips: 3`** (ou plus selon le nombre de points).
   - Dis : *« Ici, plusieurs points sont coplanaires sur chaque face du cube. Sans les flips, l'enveloppe convexe brute crée des triangles valides mais pas forcément de Delaunay. Avec la case cochée, l'algorithme de flipping avec la file `Ac` détecte les paires de triangles coplanaires, teste le critère du cercle circonscrit 2D dans le plan de la face et retourne les arêtes non conformes. »*

---

### Session 4 (20 min) — Antisèche : réponses simples aux questions du jury

Apprends ces **6 réponses courtes** (pas besoin de plus !) :

| Question du jury | Ta réponse simple et juste |
|---|---|
| **Pourquoi un graphe d'incidence au lieu d'une simple liste de triangles ?** | *« Avec une simple liste de triangles, il faudrait tout parcourir pour trouver les voisins d'une face. Avec le graphe d'incidence (`fg`, `fd`), chaque arête connaît directement ses deux faces : on trouve la bordure violette et on fait les flips instantanément en $O(1)$. »* |
| **À quoi sert la duplication $\mathcal{V} \to \mathcal{V}'$ ?** | *« C'est l'étape du Cours 3 p. 24-25 : on duplique chaque sommet violet en une nouvelle arête vers le nouveau point, et chaque arête violette en une nouvelle face. Ça permet de refermer le polyèdre proprement sans perdre les liens de voisinage. »* |
| **Pourquoi l'enveloppe convexe est déjà de Delaunay hors cas coplanaire ?** | *« Pour un triangle sur le bord d'un polyèdre convexe, tous les autres points sont derrière son plan. On peut donc toujours trouver une grande sphère qui passe par les 3 sommets du triangle et qui ne contient aucun autre point. Et de toute façon, flipper une arête entre deux faces non coplanaires creuserait le polyèdre et casserait la convexité. »* |
| **Pourquoi projeter dans une base orthonormée `(u, v)` pour le test 2D ?** | *« Si on supprimait juste une coordonnée (X, Y ou Z) sur une face inclinée, un cercle deviendrait une ellipse et le test de Delaunay serait faux. Poser deux axes perpendiculaires `(u, v)` directement sur le triangle conserve exactement les distances et les cercles. »* |
| **Comment gérez-vous les triangles dégénérés (3 points alignés) ?** | *« On détecte les triangles d'aire nulle grâce au produit vectoriel. Comme le point du milieu est toujours en face de la plus longue arête, on flippe cette plus longue arête : ça supprime le triangle plat et ça découpe proprement le triangle voisin en deux. »* |
| **Quelle est la complexité ?** | *« Pour l'enveloppe convexe incrémentale : $O(n)$ en mémoire et $O(n^2)$ en temps (Cours 3 p. 25). Pour le flipping d'arêtes : $O(n^2)$ au pire cas (Cours 4 p. 30). »* |

---

## Check-list la veille de la soutenance
- [ ] Tester que `MiniGameEngine.exe` se lance bien et que les touches `1`, `2`, `G`, `A`, `Backspace`, `W`, `F`, `P`, `R` fonctionnent.
- [ ] Garder ouverts dans ton éditeur : `ConvexHull3D.h` et `ConvexHull3D.cpp` (sur `AddPoint`, `ShouldFlip` et `ApplyCoplanarDelaunayFlips`).
- [ ] Relire une dernière fois les 2 métaphores visuelles et le tableau de la Session 4.
