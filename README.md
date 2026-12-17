<div align="center">

# ParticlesMT

Simulation de particules 2D développée en C++ avec SFML 3. Le projet porte principalement sur l'optimisation des performances et le multithreading d'une simulation existante.

[![C++23](https://img.shields.io/badge/C%2B%2B-23-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/cpp/23)
[![SFML 3](https://img.shields.io/badge/SFML-3.0-8CC445?style=for-the-badge&logo=sfml&logoColor=white)](https://www.sfml-dev.org/)
[![Multithreading](https://img.shields.io/badge/Multithreading-Enabled-6A5ACD?style=for-the-badge&logo=databricks&logoColor=white)](https://en.cppreference.com/w/cpp/thread)
[![CMake](https://img.shields.io/badge/CMake-Build-064F8C?style=for-the-badge&logo=cmake&logoColor=white)](https://cmake.org/)
[![Visual Studio](https://img.shields.io/badge/Visual_Studio-2022-5C2D91?style=for-the-badge&logo=visualstudio&logoColor=white)](https://visualstudio.microsoft.com/)

Lien du [rapport](https://docs.google.com/document/d/1YHA__tIhof6DLwgYcCE0-0vlyVbGQ4mYRdE3kaFnG9c/edit?usp=sharing)

</div>

## Contexte et démarche du projet

Le code original de la simulation nous a été fourni. Notre objectif n'était donc pas de créer le moteur de simulation initial, mais de reprendre cette base pour en améliorer les performances et faire évoluer son architecture.

**Notre démarche s'est déroulée en deux grandes étapes :**

1. **Optimiser d'abord la version monothread.** Avant de chercher à répartir le travail sur plusieurs coeurs, nous avons étudié les traitements coûteux de la simulation et travaillé à réduire leur coût dans la version séquentielle. Cette étape était essentielle : paralléliser un code inutilement coûteux aurait simplement réparti un travail qui pouvait déjà être mieux optimisé. La version monothread optimisée sert également de référence pour mesurer les gains apportés ensuite.
2. **Introduire ensuite le multithreading.** Une fois cette base optimisée, nous avons réparti les traitements adaptés à l'exécution parallèle entre plusieurs threads, en veillant à gérer les accès concurrents et à préserver le résultat de la simulation.

À cela s'ajoutent deux fonctionnalités bonus développées sur le projet : le système de particules **Conflictual** et le **trou noir** interactif.

En résumé, le travail réalisé porte sur :
- l'optimisation de la simulation monothread ;
- la parallélisation des traitements et la mise en place d'un pool de threads ;
- la vérification de l'équivalence des résultats entre les modes mono et multi ;
- les outils de profiling et de benchmark ;
- les bonus Conflictual et trou noir.

## Présentation de la simulation

La simulation représente des particules évoluant dans un espace 2D. Elles sont soumises à la gravité, à une légère turbulence et aux interactions avec les autres particules et avec la souris.

Deux matériaux sont présents dans la simulation de base :
- **Sable** : les particules interagissent par collision et se repoussent lorsqu'elles se chevauchent.
- **Glu (Goo)** : en plus des collisions, les particules proches exercent une cohésion entre elles, ce qui leur permet de former des amas.

Une frame est découpée en plusieurs sous-pas. Chaque sous-pas effectue notamment l'intégration des positions, la construction de la grille spatiale, la résolution des collisions et le traitement de la cohésion.

## Travail réalisé

### 1. Optimisation monothread

La première partie du travail a consisté à améliorer les performances de la simulation en conservant une exécution séquentielle.

Nous avons travaillé sur les étapes coûteuses du calcul, notamment :
- l'intégration et la mise à jour des particules ;
- la détection et la résolution des collisions ;
- la recherche des particules voisines grâce à la grille spatiale ;
- la réduction du coût des opérations effectuées dans les boucles critiques.

L'idée directrice était de diminuer le temps nécessaire à une frame **sans changer le comportement attendu de la simulation**.

Cette étape est importante dans la démarche du projet : elle fournit une version monothread plus efficace, qui devient ensuite le point de comparaison du mode multithread. Les performances du multithreading doivent donc être évaluées par rapport à cette version optimisée, et non uniquement par rapport au code initial fourni.

### 2. Multithreading

Après le travail d'optimisation monothread, nous avons ajouté une exécution multithread.

Le projet propose deux modes :
- **Mono-thread** : exécution séquentielle de référence.
- **Multi-thread** : répartition de certains traitements entre plusieurs threads.

Un pool de threads conserve des workers actifs afin d'éviter de recréer des threads à chaque opération. Il permet de distribuer des tâches et de paralléliser des boucles de calcul lorsque les données et les dépendances le permettent.

La résolution des collisions demande une attention particulière : plusieurs tâches ne doivent pas modifier simultanément les mêmes particules. Le traitement multithread est donc organisé pour limiter les conflits d'accès et les conditions de concurrence.

Le but n'est pas seulement d'obtenir davantage de FPS, mais de paralléliser proprement une simulation dont le résultat doit rester cohérent avec celui de la version monothread.

### 3. Vérification de l'équivalence mono / multi

Un mode de test compare les résultats de deux simulations initialisées avec les mêmes paramètres et la même graine aléatoire :
- une simulation monothread ;
- une simulation multithread.

Une empreinte (checksum) est calculée à partir des données des particules et comparée au fil des frames. Le test signale une divergence si les deux exécutions ne produisent plus le même résultat.

Cette vérification permet de détecter des erreurs de parallélisation, notamment celles qui pourraient être liées aux accès concurrents ou à l'ordre des opérations.

### 4. Fonctionnalités bonus

Ces deux mécaniques ne faisaient pas partie de la simulation initiale fournie. Elles ont été ajoutées en complément du travail d'optimisation et de multithreading.

#### Conflictual : affrontement entre particules

Deux particules spéciales, de type Conflictual, sont intégrées à la simulation. Lorsqu'elles se rencontrent, la simulation se met en pause et une séquence cinématique mène à un duel.

Le système de combat comprend notamment :
- une attraction permettant de rapprocher les deux particules ;
- un zoom cinématique sur leur rencontre ;
- une bannière annonçant le duel ;
- un affrontement avec points de vie et dégâts ;
- un écran de fin de combat et un retour à la simulation ;
- la suppression de la particule perdante.

Le mode de lancement permet de choisir d'activer ou non ces particules spéciales.

#### Trou noir interactif

Le trou noir est une mécanique bonus contrôlée à la souris. Tant que le bouton molette est maintenu, les particules proches sont attirées vers le curseur. Celles qui entrent dans la zone centrale sont absorbées et supprimées de la simulation.

Le nombre de particules absorbées est comptabilisé et affiché par le rendu du trou noir.

## Fonctionnalités

| Fonctionnalité | Description |
|---|---|
| Simulation de particules | Sable, glu, gravité et turbulence |
| Interactions souris | Attraction et répulsion des particules |
| Optimisation monothread | Optimisation préalable des traitements séquentiels |
| Modes mono et multi | Comparaison des deux modes d'exécution |
| Pool de threads | Workers persistants et distribution de tâches |
| Grille uniforme | Recherche spatiale des particules voisines |
| Test d'équivalence | Comparaison des résultats mono / multi par checksum |
| Profiler et HUD | Informations sur la simulation et temps par étape |
| Benchmark | Mesures avec plusieurs nombres de threads |
| Trace de performance | Export d'une trace consultable avec Perfetto |
| Bonus Conflictual | Duel cinématique entre deux particules spéciales |
| Bonus trou noir | Attraction et absorption des particules |

## Contrôles

### Clavier

| Touche | Action |
|---|---|
| `M` | Basculer entre le mode monothread et le mode multithread. |
| `Flèche haut` ou `+` | Augmenter le nombre de threads utilisés. |
| `Flèche bas` ou `-` | Diminuer le nombre de threads utilisés. Le nombre est limité à un minimum de 1 et un maximum de 64. |
| `Espace` | Mettre la simulation en pause ou reprendre son exécution. |
| `R` | Réinitialiser la simulation et replacer les particules. Réinitialise également l'état du duel Conflictual si ce mode est actif. |
| `C` | Démarrer ou arrêter le défi de particules. Lorsqu'il est démarré, la simulation repart avec un petit nombre de particules et le défi en ajoute progressivement. |
| `D` | Activer ou désactiver l'attraction magnétique des deux particules Conflictual. Cette touche n'a d'effet que dans le mode avec Conflictual. |
| `T` | Démarrer l'enregistrement d'une trace de performance. |
| `F12` | Enregistrer une capture d'écran au format PNG. |
| `Échap` | Fermer la fenêtre de simulation. |

### Souris

| Action | Effet |
|---|---|
| Maintenir le clic gauche | Attirer les particules vers le curseur. |
| Maintenir le clic droit | Repousser les particules autour du curseur. |
| Maintenir le clic molette | Activer le trou noir : les particules proches sont attirées et celles qui atteignent sa zone centrale sont absorbées. |
| Clic gauche sur le bouton de retour, après un duel terminé | Revenir à la simulation et retirer la particule perdante. |

Les interactions de souris sont prises en compte lorsque la fenêtre possède le focus.

## Lancement de l'application

Au lancement sans argument, un menu console propose les choix suivants :

| Choix | Action |
|---|---|
| `1` | Lancer la simulation sans les particules Conflictual. |
| `2` | Lancer la simulation avec les deux particules Conflictual et le système de duel. |
| `3` | Lancer le test d'équivalence mono / multi. |
| `4` | Lancer le benchmark de performances. |
| `5` | Générer une capture d'écran automatique. |
| `0` | Quitter. |

Des arguments en ligne de commande sont également prévus :

```bash
ParticlesMT.exe --test
ParticlesMT.exe --bench
ParticlesMT.exe --capture
ParticlesMT.exe --capture-multi
```

## Tests et mesures de performances

### Test mono / multi

Le test compare deux simulations configurées de manière identique. Les paramètres par défaut sont :
- 20 000 particules ;
- 300 frames ;
- une graine aléatoire identique pour les deux simulations.

Les checksums permettent de vérifier que la version multithread conserve le résultat de la version monothread.

### Benchmark

Le benchmark compare plusieurs configurations de threads :
- 1 thread ;
- 2 threads ;
- 4 threads ;
- 8 threads.

Les paramètres par défaut prévoient 60 000 particules, 30 frames de chauffe et 120 frames mesurées. Les résultats sont exportés au format CSV dans le dossier de résultats du projet.

Les mesures doivent être réalisées en configuration **Release**. Les performances dépendent du processeur, du nombre de coeurs disponibles et de la configuration de compilation. Les gains doivent être évalués à partir des résultats mesurés sur la machine utilisée.

### Profiling

Le HUD présente des informations sur la simulation et les temps associés aux différentes étapes. La touche `T` permet de lancer l'enregistrement d'une trace de performance au format JSON, exploitable avec [Perfetto](https://ui.perfetto.dev/).

## Technologies

- C++
- SFML 3
- `std::jthread` et `std::stop_token`
- Mutex et variables de condition
- Visual Studio

## Compilation

Le dépôt contient une solution Visual Studio (`.sln`).

1. Cloner le dépôt :

   ```bash
   git clone https://github.com/0ri0546/ParticlesMT.git
   ```

2. Ouvrir la solution du projet dans Visual Studio.
3. Sélectionner la configuration et la plateforme souhaitées.
4. Compiler puis lancer l'application.

SFML 3 est présent dans le dossier `ThirdParty/SFML` du dépôt.

## Organisation du projet

```text
ParticlesMT/
├── 09_Particles_SFML/
│   ├── ParticleSimulation.*   # Simulation, intégration et collisions
│   ├── ParticleWindow.*       # Fenêtre, boucle principale et contrôles
│   ├── ParticleRenderer.*     # Génération des sommets et rendu
│   ├── ParticleTest.*         # Test d'équivalence mono / multi
│   ├── ParticleBench.*        # Benchmarks
│   ├── BattleSystem.*         # Logique du duel Conflictual
│   ├── BattleRenderer.*       # Rendu du duel
│   ├── BlackHoleSystem.*      # Logique du trou noir
│   └── BlackHoleRenderer.*    # Rendu du trou noir
├── Common/
│   ├── ThreadPool.*           # Pool de threads
│   ├── UniformGrid.*          # Grille spatiale
│   ├── Profiler.*             # Mesure des étapes
│   ├── TraceRecorder.*        # Enregistrement des traces
│   └── ...
├── ThirdParty/
│   └── SFML/
└── Projet09_Sujet1_Particules.sln
```

## Objectifs techniques

Le projet explore plusieurs enjeux de programmation système et d'optimisation :
- améliorer une base de code existante avant de chercher à la paralléliser ;
- identifier les goulots d'étranglement et mesurer les coûts réels ;
- répartir les calculs entre plusieurs threads ;
- maîtriser les accès concurrents et les synchronisations ;
- vérifier la cohérence des résultats entre exécution séquentielle et parallèle ;
- comparer les performances selon le nombre de threads.

---

**À retenir :** la simulation de départ a été fournie. Notre contribution se concentre sur l'optimisation monothread réalisée en premier, puis sur l'ajout du multithreading, ainsi que sur les deux fonctionnalités bonus Conflictual et trou noir.

<div align="center">
Par Lucas Marcucci et Dylan Hollemaert
</div>
