# Préparation à la Soutenance — Enveloppe Convexe Incrémentale 3D & Triangulation de Delaunay 3D

Ce document explique l'architecture, les structures de données et les algorithmes implémentés dans **MiniGameEngine** en conformité stricte avec les supports de cours (*Cours 1* à *Cours 5*).

---

## 1. Vue d'ensemble & Correspondance avec le cours

| Notion du cours | Référence PDF | Implémentation dans le projet |
|---|---|---|
| Orientation 3D ($\det / \text{Orient3D}$) | Cours 1 p.5, Cours 2 p.12 | `GeometryPredicates::Orient3D` (`GeometryTypes.h`) |
| Relation d'Euler ($n_S - n_A + n_F = 2$, $3n_F = 2n_A$) | Cours 2 p.9, p.15 | `SurfaceStats::EulerOk()` (`ConvexHull3D.h`) |
| Graphe d'incidence Sommets / Arêtes / Facettes | Cours 2 p.10-11, p.16 | `HullMesh`, `HullEdge`, `HullFace` (`ConvexHull3D.h`) |
| Enveloppe convexe incrémentale 3D (R/B/V + $\mathcal{V} \to \mathcal{V}'$) | Cours 3 p.22-25 | `HullMesh::InitTetrahedron`, `HullMesh::AddPoint` (`ConvexHull3D.cpp`) |
| Cercle circonscrit & puissance d'un point $\Sigma(X)$ | Cours 2 p.13, Cours 4 p.28-29 | `InCircumcircle2D` (`ConvexHull3D.cpp`) |
| Flipping d'arêtes avec liste $\mathcal{A}_c$ | Cours 4 p.30 | `HullMesh::FlipEdge`, `ConvexHull3D::ApplyCoplanarDelaunayFlips` (`ConvexHull3D.cpp`) |

### En quoi l'implémentation actuelle respecte strictement le cours

1. **Aucun algorithme hors-cours ni bibliothèque géométrique externe** :
   - Le projet n'utilise ni Quickhull, ni Divide & Conquer 3D, ni Bowyer-Watson 3D, ni CGAL/Qhull.
   - Toute la chaîne géométrique repose exclusivement sur les algorithmes et définitions vus dans les 5 PDFs de cours et précisés dans le cahier des charges.
2. **Respect fidèle des requêtes géométriques (`Cours 1 p.5`, `Cours 2 p.12`)** :
   - L'orientation 3D (`GeometryPredicates::Orient3D`) calcule exactement le déterminant / volume algébrique signé $6 V_T = (\overrightarrow{P_1P_2} \wedge \overrightarrow{P_1P_3}) \cdot \overrightarrow{P_1P_4}$ en double précision pour tester si un point se trouve dans $E_+$ ou $\text{int}(E_-)$.
3. **Structure de données identique au cours (`Cours 2 p.10, 11, 16`)** :
   - `HullMesh` stocke explicitement les trois tables du cours : **sommets** (`vertexEdge`), **arêtes** (`s1`, `s2`, `fg`, `fd`) et **faces** (`v[3]`, `e[3]` parcourues dans le sens trigonométrique vu de l'extérieur).
   - La relation d'Euler $n_S - n_A + n_F = 2$ (polyèdre de genre $h=0$, `Cours 2 p.9, 15`) est vérifiée et affichée en temps réel dans l'interface (`Euler OK`).
4. **Déroulement pas à pas de l'enveloppe convexe incrémentale 3D (`Cours 3 p.22-25`)** :
   - **Étape 1 (`InitTetrahedron`)** : construction du tétraèdre initial $\mathcal{C}_4$ avec 4 points non coplanaires et orientation vers l'extérieur.
   - **Étape 2a (`AddPoint`)** : si aucune face n'est bleue, $P_{q+1} \in \mathcal{C}_q$ et le graphe reste inchangé.
   - **Étape 2b (`AddPoint`)** : marquage des faces (Bleu / Rouge), puis des arêtes (Rouge / Bleu / Violet), puis des sommets **dans l'ordre exact du pseudo-code du cours p.23** (Rouge $\to$ Bleu $\to$ Violet), suppression des éléments bleus, **duplication du sous-graphe violet $\mathcal{V} \to \mathcal{V}'$** (`dupEdge[v]`) et reconnexion des liens entre $\mathcal{V}$, $\mathcal{V}'$ et $P_{q+1}$.
5. **Respect du critère de Delaunay et du flipping d'arêtes (`Cours 2 p.13`, `Cours 4 p.28-30`)** :
   - `ConvexHull3D::ApplyCoplanarDelaunayFlips` applique littéralement le pseudo-code du **Cours 4 p.30** : initialisation de la file $\mathcal{A}_c$ avec les arêtes vivantes, extraction d'une arête $A$, mise à jour locale du quadrilatère $(S_1, S_2, S_3, S_4, A_1, A_2, A_3, A_4, T_1, T_2)$ dans `HullMesh::FlipEdge`, puis réinsertion des 4 arêtes de bord $\{A_1, A_2, A_3, A_4\}$ dans $\mathcal{A}_c$.
   - Le test de Delaunay 2D sur deux triangles adjacents coplanaires (`InCircumcircle2D`) résout le système linéaire du centre du cercle circonscrit (**Cours 2 p.13**) dans une base orthonormée du plan commun et évalue la puissance $\Sigma(D) = \|\overrightarrow{DO}\|^2 - r^2 < 0$ (**Cours 4 p.28-29**).
   - Le cas des **triangles dégénérés** (3 points alignés) est détecté et corrigé par flip de la plus longue arête, comme demandé dans les précisions du sujet.
6. **Code concis et lisible pour la soutenance** :
   - Les noms des variables (`s1, s2, fg, fd`, `Red / Blue / Violet`, `Ac`, `t1, t2, a1..a4, s1..s4`) reprennent directement les notations du cours, rendant la lecture en direct devant le jury immédiate.

---

## 2. Structure de données : Graphe d'incidence orienté (`HullMesh`)

Conformément au **Cours 2 (p. 10, 11 et 16)**, le bord du polyèdre convexe est représenté par un graphe d'incidence explicite à trois niveaux :

1. **Sommets** (`vertexEdge[i]` et `vertexMark[i]`) :
   - Indexés par l'indice du point dans le nuage `points`.
   - Chaque sommet sur l'enveloppe référence une arête vivante incidente (`-1` si le point est intérieur).
2. **Arêtes** (`HullEdge`) :
   - Sommet initial `s1`, sommet final `s2`.
   - Face gauche `fg` (parcourt l'arête dans le sens `s1 -> s2`) et face droite `fd` (parcourt l'arête dans le sens `s2 -> s1`).
   - Drapeau `alive` et marque `mark` (`Red`, `Blue`, `Violet`).
3. **Facettes** (`HullFace`) :
   - 3 sommets `v[0], v[1], v[2]` orientés dans le **sens trigonométrique (CCW) vu de l'extérieur**.
   - 3 arêtes incidentes `e[0], e[1], e[2]` parcourues dans le même sens (`e[i]` relie `v[i]` à `v[(i+1)%3]`).

```mermaid
graph TD
    subgraph Sommets
        S1["Sommet s1 (vertexEdge)"]
        S2["Sommet s2 (vertexEdge)"]
        S3["Sommet s3 (vertexEdge)"]
    end
    subgraph Aretes
        A1["Arete e : s1 -> s2 (fg = F1, fd = F2)"]
    end
    subgraph Facettes
        F1["Face gauche F1 : (s1, s2, s3) CCW"]
        F2["Face droite F2 : (s2, s1, s4) CCW"]
    end
    S1 --- A1
    S2 --- A1
    A1 --- F1
    A1 --- F2
```

### Convention d'orientation (Cours 1 p.5 & Cours 2 p.12)
Pour une facette $(A, B, C)$, le prédicat en double précision :
$$\text{Orient3D}(A, B, C, P) = (\overrightarrow{AB} \wedge \overrightarrow{AC}) \cdot \overrightarrow{AP} = 6 \cdot V_{\text{alg}}(A, B, C, P)$$
- $> 0$ : $P$ est du côté extérieur (face **visible** depuis $P$, $P \in \text{int}(E_-)$).
- $\le 0$ : $P$ est du côté intérieur ou dans le plan de la face ($P \in E_+$).

---

## 3. Algorithme 1 : Enveloppe convexe incrémentale 3D (`ConvexHull3D`)

Référence : **Cours 3, pages 22 à 25**.

### Étape 1 — Tétraèdre initial $\mathcal{C}_4$ (`InitTetrahedron`)
1. On sélectionne 4 points non coplanaires ($|\text{Orient3D}| > \varepsilon$).
2. On calcule leur barycentre $G = \frac{1}{4}(P_0 + P_1 + P_2 + P_3)$ (strictement intérieur).
3. Pour chacune des 4 faces, si $\text{Orient3D}(i, j, k, G) > 0$, on échange $j$ et $k$ afin que la normale pointe vers l'extérieur.
4. On crée les 6 arêtes et on relie leurs faces gauches/droites (`fg` / `fd`).

### Étape 2 — Insertion incrémentale d'un point $P_{q+1}$ (`AddPoint`)

```mermaid
flowchart LR
    A["1. Marquage des faces (Bleu = visible, Rouge = non visible)"] --> B{"Aucune face bleue ?"}
    B -- Oui --> C["Etape 2a : P est dans Cq (rien a faire)"]
    B -- Non --> D["2. Marquage aretes puis sommets (R / B / V)"]
    D --> E["3. Suppression des elements bleus"]
    E --> F["4. Duplication V -> V' (S violet -> A'=[S,P], A violet -> F'=(u,v,P))"]
    F --> G["5. Reconnexion en O(1) via dupEdge[S]"]
```

1. **Marquage des faces** :
   - **Bleu** si $\text{Orient3D}(F, P_{q+1}) > \varepsilon$ (visible depuis $P_{q+1}$).
   - **Rouge** sinon ($P_{q+1} \in E_+$).
   - Si aucune face n'est bleue, $P_{q+1} \in \mathcal{C}_q$ : on s'arrête (**étape 2a**).
2. **Marquage des arêtes** (Cours 3 p.23) :
   - 2 faces rouges $\implies$ arête **Rouge**.
   - 2 faces bleues $\implies$ arête **Bleue**.
   - 1 face rouge et 1 face bleue $\implies$ arête **Violette** (bordure / horizon).
3. **Marquage des sommets** (dans l'ordre exact du cours p.23 : Rouge $\to$ Bleu $\to$ Violet, pour que Violet écrase Rouge/Bleu).
4. **Suppression des éléments bleus** (`alive = false` sur faces/arêtes bleues, `vertexEdge[v] = -1` sur sommets bleus).
5. **Duplication du sous-graphe violet $\mathcal{V} \to \mathcal{V}'$ et reconnexion** (Cours 3 p.24-25) :
   - Chaque sommet violet $S \in \mathcal{V}$ est dupliqué en une nouvelle arête $A' = [S, P_{q+1}] \in \mathcal{V}'$, mémorisée dans `dupEdge[S]`.
   - Chaque arête violette $A \in \mathcal{V}$ est dupliquée en une nouvelle face $F' = (u, v, P_{q+1}) \in \mathcal{V}'$ en conservant le sens $(u \to v)$ de l'ancienne face bleue supprimée (ce qui garantit automatiquement l'orientation CCW vers l'extérieur !).
   - Reconnexion directe en $O(1)$ :
     - Dans $A$, l'ancienne face bleue est remplacée par $F'$.
     - `dupEdge[v]` (orientée $v \to P_{q+1}$) reçoit `fg = F'`.
     - `dupEdge[u]` (orientée $u \to P_{q+1}$, parcourue $P_{q+1} \to u$ dans $F'$) reçoit `fd = F'`.

### Complexité (Cours 3 p.25)
- **Mémoire** : $O(n)$ (un polyèdre triangulaire à $n_S \le n$ sommets a au plus $3n - 6$ arêtes et $2n - 4$ faces).
- **Temps** : chaque étape $q$ parcourt les éléments de $\mathcal{C}_q$ en $O(q)$, soit $\sum_{q=4}^{n-1} O(q) = O(n^2)$.

---

## 4. Algorithme 2 : Cas des triangles coplanaires et dégénérés (`ConvexHull3D::ApplyCoplanarDelaunayFlips`)

Références : **Cours 2 (p. 12-13)** et **Cours 4 (p. 28-30)**.

### Pourquoi l'enveloppe convexe a déjà la propriété de Delaunay hors cas coplanaire ?
Soit $F = (a, b, c)$ une facette triangulaire de $\partial\mathcal{C}$ portée par son hyperplan d'appui $H_F$.
Tous les autres sommets de $\mathcal{C}$ sont dans le demi-espace fermé $E_+$.
- Si deux faces adjacentes $F = (a, b, c)$ et $G = (b, a, d)$ sont **non coplanaires**, alors $d \in \text{int}(E_+)$ (strictement derrière $H_F$). En choisissant une sphère passant par $(a, b, c)$ dont le centre est suffisamment éloigné dans la direction de la normale extérieure de $F$, cette sphère ne contient aucun point de $\mathcal{C}$ dans son intérieur. De plus, flipper l'arête $(a, b)$ détruirait la convexité du polyèdre.
- En revanche, si $F$ et $G$ sont **coplanaires** ($d \in H_F$), toute sphère passant par $(a, b, c)$ coupe le plan $H_F$ selon le **cercle circonscrit 2D** de $(a, b, c)$. La triangulation d'une face polygonale à plus de 3 sommets coplanaires n'est pas unique : il faut donc vérifier le **critère de Delaunay 2D** dans le plan commun et appliquer un **flipping d'arêtes** si nécessaire.

### Critère de Delaunay 2D dans un plan 3D quelconque (`InCircumcircle2D`)
> **Point clé mathématique** : projeter simplement un plan oblique sur le plan $XY$, $XZ$ ou $YZ$ en supprimant une coordonnée est une transformation affine qui **déforme les cercles en ellipses** et fausse le critère de Delaunay !

Nous construisons donc une **base orthonormée $(\vec{u}, \vec{v})$** directement dans le plan de $(a, b, c)$ (projection isométrique exacte) :
$$\vec{u} = \frac{\overrightarrow{ab}}{\|\overrightarrow{ab}\|}, \quad \vec{n} = \frac{\overrightarrow{ab} \wedge \overrightarrow{ac}}{\|\overrightarrow{ab} \wedge \overrightarrow{ac}\|}, \quad \vec{v} = \vec{n} \wedge \vec{u}$$
Dans ce repère local d'origine $a$ : $A=(0,0)$, $B=(b_x, 0)$, $C=(c_x, c_y)$, $D=(d_x, d_y)$.
1. **Centre $O=(o_x, o_y)$ et rayon $r$ du cercle circonscrit** (système linéaire du **Cours 2 p.13**) :
   $$o_x = \frac{b_x}{2}, \qquad o_y = \frac{c_x^2 + c_y^2 - 2 c_x o_x}{2 c_y}, \qquad r^2 = o_x^2 + o_y^2$$
2. **Puissance de $D$ par rapport au cercle circonscrit** (**Cours 4 p.28-29**) :
   $$\Sigma(D) = \|\overrightarrow{DO}\|^2 - r^2 < 0 \iff D \in \text{int}(\mathcal{B})$$
3. Avant de flipper, on vérifie également la **stricte convexité** du quadrilatère $(S_1, S_4, S_2, S_3)$ afin d'éviter tout retournement de triangle.

### Gestion des triangles dégénérés
Lors de l'insertion incrémentale avec des points colinéaires sur une arête de l'horizon, une facette $T = (a, b, c)$ d'aire nulle ($\|\overrightarrow{ab} \wedge \overrightarrow{ac}\| \le \varepsilon$) peut apparaître.
- Le sommet du milieu est toujours opposé à la **plus longue arête** de $T$.
- Si l'arête $e$ est la plus longue arête d'un triangle dégénéré $T_1$ et que son voisin $T_2$ est non dégénéré, le flip de $e$ remplace $(T_1, T_2)$ par deux triangles valides qui découpent proprement $T_2$ au point du milieu.

### Algorithme de flipping d'arêtes (`ConvexHull3D::ApplyCoplanarDelaunayFlips`, Cours 4 p.30)
1. Construire le graphe d'incidence via `ConvexHull3D::BuildMesh`.
2. Initialiser la file $\mathcal{A}_c$ avec toutes les arêtes vivantes.
3. Tant que $\mathcal{A}_c \neq \emptyset$ (avec garde-fou de terminaison) :
   - Retirer une arête $A$ de $\mathcal{A}_c$.
   - Si `ShouldFlip(A)` (cas dégénéré ou coplanaire non Delaunay) :
     - Appeler `mesh.FlipEdge(A)` qui met à jour $A$, $T_1$, $T_2$ et les liens de $A_2, A_4, S_1, S_2, S_3, S_4$.
     - Réinsérer les 4 arêtes de bord $\{A_1, A_2, A_3, A_4\}$ dans $\mathcal{A}_c$.

---

## 5. Rendu 3D, Éclairage, Texturation et Démonstration

- **Éclairage (`shaders/lit.vert`, `shaders/lit.frag`)** : modèle Blinn-Phong avec lumière directionnelle, composante ambiante hémisphérique, diffuse et spéculaire.
- **Vérification visuelle de l'orientation** : lorsque *Double-Sided Lighting* est décoché, les faces vues de l'intérieur (`!gl_FrontFacing`) sont teintées en rouge foncé — cela permet de prouver immédiatement en soutenance que toutes les normales pointent bien vers l'extérieur.
- **Texturation procédurale (`Renderer::BuildProceduralTexture`, `DynamicMesh::AddTriangle`)** : texture damier + grille générée en mémoire (sans dépendance externe) avec coordonnées UV par projection planaire selon l'axe dominant de la normale, garantissant une continuité visuelle sur les faces coplanaires.
- **Scénario de démonstration conseillé en soutenance** :
  1. Lancer le programme en mode **Convex Hull 3D (`1`)**, montrer la distribution *Solid Sphere* : `Euler OK`, `Coplanar flips = 0` (aucune face coplanaire).
  2. Passer à la distribution **Coplanar Cube** : cocher/décocher **`Delaunay Flips (coplanar)`** pour comparer l'enveloppe convexe brute et l'enveloppe après flipping d'arêtes coplanaires (observer les diagonales changer en direct sur les faces du cube et le compteur `Coplanar flips`).
  3. Utiliser `A` (ajouter un point aléatoire), `Backspace` (retirer le dernier point), `W`/`F`/`P` (filaire / faces / points), et basculer *Texture* et *Double-Sided Lighting*.

---

## 6. Questions fréquentes de soutenance

1. **Pourquoi utiliser un graphe d'incidence Sommets / Arêtes / Facettes plutôt qu'une simple liste de triangles ?**
   - Une liste de triangles impose une recherche en $O(F)$ pour trouver les voisins d'une face ou l'horizon. Avec le graphe d'incidence (`fg`, `fd`, `e[3]`), l'accès aux faces adjacentes d'une arête, la duplication $\mathcal{V} \to \mathcal{V}'$ et le `FlipEdge` s'effectuent tous en **$O(1)$**.
2. **Pourquoi la relation d'Euler $V - E + F = 2$ est-elle toujours vérifiée ?**
   - Le bord d'un polyèdre convexe 3D est topologiquement isomorphe à une sphère (genre $h = 0$, **Cours 2 p. 9 et 15**). Comme toutes les faces sont triangulaires, on a aussi $3F = 2E$, donc $E = 3V - 6$ et $F = 2V - 4$.
3. **Pourquoi ne flippe-t-on pas les arêtes entre deux triangles non coplanaires ?**
   - D'une part ils vérifient déjà le critère de sphère circonscrite vide sur $\text{conv}(\mathcal{S})$, et d'autre part flipper une arête d'angle dièdre strictement inférieur à $\pi$ créerait une arête rentrante (perte de convexité).
4. **Comment garantit-on la terminaison de l'algorithme de flipping ?**
   - En 2D (dans chaque face coplanaire), chaque flip strict augmente strictement le vecteur trié des angles minimaux (ou diminue la fonctionnelle d'énergie de Delaunay) : on ne peut jamais revisiter une triangulation déjà vue, le nombre de flips est au plus $O(n^2)$ (**Cours 4 p. 30**). L'epsilon relatif `kCircleEps * (1 + rSq)` évite les oscillations numériques sur 4 points cocirculaires (comme les 4 coins d'un carré).
