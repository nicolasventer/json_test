# Spécification du DSL de test JSON

## 1. Vue d'ensemble

Cette spécification définit un langage spécifique au domaine (_Domain-Specific Language_, DSL) basé sur JSON pour tester un système, simuler des échanges de données, faire avancer le temps et vérifier son comportement.

Un fichier décrit une suite de tests. Chaque test contient une liste ordonnée d'étapes, représentées par des tableaux JSON dont le premier élément identifie l'opération.

```json
{
	"name": "Suite de démarrage et d'arrêt",
	"use_virtual_time": true,
	"tests": [
		{
			"name": "Démarrage du dispositif",
			"steps": [
				["reset_expect"],
				["receive", "cmd", { "value": "START" }],
				["sleep_ms", 100],
				["expect_send", "state", { "status": "RUNNING" }]
			]
		},
		{
			"name": "Absence de message d'erreur",
			"steps": [["reset_expect"], ["receive", "cmd", { "value": "START" }], ["sleep_ms", 100], ["expect_not_send", "error"]]
		}
	]
}
```

## 2. Structure de la suite et des tests

### 2.1 Suite de tests

La racine du document est une suite de tests contenant les champs suivants :

| Champ              | Type    | Description                                                                                          |
| ------------------ | ------- | ---------------------------------------------------------------------------------------------------- |
| `name`             | chaîne  | Nom de la suite de tests.                                                                            |
| `use_virtual_time` | booléen | `true` : le temps avance sans attendre. `false` : `sleep_ms` attend en temps réel.                   |
| `config_override`  | objet   | Écrase des valeurs par défaut qui peuvent servir dans une configuration. Tient lieu de variables. Tous les champs et sous-champs sont optionnels. Voir 2.3. Optionnel. |
| `tests`            | tableau | Liste des tests de la suite.                                                                         |

### 2.2 Champs d'un test

Chaque élément de `tests` est un objet comportant les champs suivants :

| Champ   | Type    | Description                        |
| ------- | ------- | ---------------------------------- |
| `name`  | chaîne  | Nom du test.                       |
| `steps` | tableau | Liste ordonnée des étapes du test. |

### 2.3 `config_override`

`config_override` est un champ optionnel de la suite. Il écrase des valeurs par défaut qui peuvent servir dans une configuration. Il tient lieu de système de variables : la suite écrit les valeurs qu'elle impose et omet les autres.

Chaque champ peut être omis, à chaque profondeur. L'objet vide `{}` n'écrase aucune valeur.

```json
"config_override": { "periodMs": 100 }
```

## 3. Liste des mots-clés

| Mot-clé                    | Syntaxe                                                                                                        | Description                                                                                                               |
| -------------------------- | -------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------- |
| `receive`                  | `["receive", topic, data]`                                                                                     | Simule la réception de données par le système.                                                                            |
| `periodic_receive`         | `["periodic_receive", period_ms, topic, data]` ou `["periodic_receive", "stop", topic]`                        | Arme ou arrête une réception répétée. Chaque période, quand le temps avance, rejoue `receive`.                            |
| `expect_send`              | `["expect_send", topic, expected]`                                                                             | Vérifie immédiatement les données déjà envoyées par le système pour le topic spécifié.                                    |
| `periodic_expect_send`     | `["periodic_expect_send", period_ms, topic, expected]` ou `["periodic_expect_send", "stop", topic]`            | Arme ou arrête une vérification répétée. Chaque période, quand le temps avance, rejoue `expect_send`.                     |
| `expect_not_send`          | `["expect_not_send", topic]`                                                                                   | Vérifie immédiatement qu'aucune donnée du topic spécifié n'a été envoyée depuis le dernier `reset_expect`.                |
| `periodic_expect_not_send` | `["periodic_expect_not_send", period_ms \| "stop", topic]`                                                     | Arme ou arrête une vérification d'absence répétée. Chaque période, quand le temps avance, rejoue `expect_not_send`.       |
| `sleep_ms`                 | `["sleep_ms", milliseconds]`                                                                                   | Fait avancer le temps du nombre de millisecondes spécifié.                                                                |
| `reset_expect`             | `["reset_expect"]`                                                                                             | Définit un nouveau point de référence pour les vérifications négatives des envois. Ne réinitialise pas l'état du système. |

## 4. Données et simulation des échanges

Les données sont spécifiées directement à l'aide des types de valeurs JSON : objets, tableaux, chaînes de caractères, nombres, booléens et `null`.

### 4.1 `receive`

Syntaxe :

```json
["receive", topic, data]
```

Simule la réception de données par le système. L'argument `data` est une valeur JSON littérale.

Exemple :

```json
["receive", "sensor", { "temperature": 25 }]
```

### 4.2 `$comment`

L'objet racine des données de `receive`, `expect_send`, `periodic_receive` et `periodic_expect_send` peut contenir le champ `$comment`, une chaîne. Il documente cet objet. Il n'est pas un champ du message : la comparaison partielle l'ignore, et le test généré ne l'affecte pas. Le générateur l'écrit en commentaire `//` juste avant le bloc de l'étape.

`$comment` peut contenir des retours à la ligne. Chaque ligne devient un commentaire `//`.

Exemple :

```json
["receive", "cmd", { "$comment": "Ordre de démarrage\nEnvoyé au dispositif", "value": "START" }]
```

```json
["expect_send", "response", { "$comment": "Le dispositif a démarré", "status": "OK" }]
```

### 4.3 Listes

Un champ peut être une liste.

Dans `receive`, la liste s'écrit par ses éléments, dans l'ordre des cases. Chaque élément est une valeur exacte : scalaire, objet ou liste.

```json
["receive", "config", { "probe": { "kind": "TEMP" }, "limits": [{ "level": "WARN", "value": 30.5 }, { "level": "FAULT", "value": 40 }] }]
```

```json
["receive", "config", { "matrix": [[1, 2], [3]] }]
```

Dans `expect_send`, la liste est comparée avec les opérateurs de la section 5.2.2.

Un élément de liste peut être un scalaire, un objet ou une liste. Un objet peut contenir une liste. Cette imbrication peut se répéter. Dans `receive`, chaque liste reste une suite de valeurs exactes. Dans `expect_send`, une liste imbriquée est le tableau placé après `:` ou l'opérande de `=`.

Le nom d'enum d'un champ est associé à son chemin. Un objet imbriqué se note avec des points : `probe.kind`. Dans une liste, l'index se note `*`. Chaque index, à chaque profondeur, se note ainsi : `limits.*.level`, `rows.*.*`, `groups.*.limits.*.level`. Cette clé couvre chaque case de ce niveau. Une clé qui nomme un index précis prime sur la clé étoilée.

### 4.4 `periodic_receive`

Syntaxe :

```json
["periodic_receive", period_ms, topic, data]
```

```json
["periodic_receive", "stop", topic]
```

Arme ou arrête une répétition, puis se termine. L'étape ne reçoit rien et ne fait pas avancer le temps.

`period_ms` est un entier de millisecondes, strictement positif. Les occurrences rejouent `receive` avec le même topic et les mêmes données, à chaque période, lorsque le temps avance.

`"stop"` arrête la répétition de ce topic. Sans `"stop"`, la répétition dure jusqu'à la fin du test. Un nouvel armement du même topic remplace la répétition précédente. `reset_expect` ne l'arrête pas. `periodic_expect_send` et `periodic_expect_not_send` sur le même topic restent d'autres répétitions.

Exemple :

```json
["periodic_receive", 100, "sensor", { "temperature": 25 }]
```

```json
["periodic_receive", "stop", "sensor"]
```

## 5. Vérifications

### 5.1 Comparaison partielle

Les vérifications qui comparent des données utilisent une comparaison partielle :

- Chaque champ spécifié doit correspondre à la valeur attendue.
- Les champs supplémentaires présents dans les données réelles sont autorisés.
- Les objets imbriqués suivent la même règle de comparaison partielle.
- Par défaut, les valeurs scalaires sont comparées par égalité.
- Les types JSON doivent correspondre.

Par exemple, `{ "status": "READY" }` correspond à `{ "status": "READY", "temperature": 25 }`.

### 5.2 Opérateurs de comparaison

#### 5.2.1 Scalaires

Par défaut, une valeur scalaire est comparée par égalité. La valeur écrite après `:` est cette égalité. Une paire opérateur-valeur peut être utilisée pour une autre comparaison. L'opérateur `~=` prend un second paramètre, le seuil.

| Opérateur | Signification            |
| --------- | ------------------------ |
| `=`       | Égal à                   |
| `!=`      | Différent de             |
| `>`       | Supérieur à              |
| `>=`      | Supérieur ou égal à      |
| `<`       | Inférieur à              |
| `<=`      | Inférieur ou égal à      |
| `~=`      | Approximativement égal à |

Exemple :

```json
["expect_send", "sensor", { "temperature": [">", 20] }]
```

```json
["expect_send", "sensor", { "temperature": ["~=", 25, 0.5] }]
```

L'opérateur est appliqué au champ correspondant. Avec `~=`, la valeur observée est approximativement égale à la valeur attendue lorsque la différence absolue est inférieure ou égale au seuil. Le seuil est un nombre positif ou nul. Dans l'exemple, la température doit être comprise entre 24,5 et 25,5.

Une égalité, écrite telle quelle ou par `=`, dont le nombre contient `.` produit `EXPECT_DOUBLE_EQ`. Le nombre est celui lu : `30.5` contient `.`. `40` et `20.0` sont des entiers et restent une égalité exacte. Dans un prédicat de `!=`, `contains` ou `not_contains`, l'égalité reste l'expression `==`.

#### 5.2.2 Listes

Dans `expect_send`, une liste se compare avec un opérateur. Le tableau placé directement après `:` est l'égalité `=`.

| Opérateur      | Signification                     |
| -------------- | --------------------------------- |
| `=`            | Égal à                            |
| `!=`           | Différent de                      |
| `contains`     | Contient                          |
| `not_contains` | Ne contient pas                   |

Un objet listé suit la comparaison partielle de la section 5.1 : les champs en plus de l'élément réel sont admis, et les opérateurs de la section 5.2.1 s'appliquent à ses feuilles.

Une liste imbriquée s'écrit par le tableau placé après `:` ou par `=`. Elle suit l'égalité ordonnée : même longueur, même ordre, comparaison de la case `i` avec l'élément `i`. Un objet peut contenir une telle liste. L'imbrication peut continuer. Dans un élément de `!=`, `contains` ou `not_contains`, cette égalité fait partie du prédicat de l'élément. Une liste écrite avec `!=`, `contains` ou `not_contains` n'est pas admise à l'intérieur d'une liste.

Opérateur `=`

- même longueur et même ordre
- la case `i` est comparée à l'élément `i`
- un élément qui est une liste suit les mêmes règles
- `["=", []]` réussit seulement si la liste réelle est vide

Opérateur `!=`

- la comparaison `=` échoue

Opérateur `contains`

- chaque élément listé correspond à un élément réel distinct
- l'ordre n'est pas lu
- les éléments réels en plus sont admis
- un élément réel ne sert qu'une fois
- `["contains", []]` réussit

Opérateur `not_contains`

- aucun élément listé n'est présent
- `["not_contains", []]` réussit

Une paire opérateur-valeur, comme `["=", "READY"]` ou `[">", 20]`, reste une comparaison scalaire, décrite à la section 5.2.1.

```json
["expect_send", "measure", { "samples": [{ "level": "FAULT", "value": ["~=", 40, 0.1] }, { "level": "WARN", "value": [">=", 30] }] }]
```

```json
["expect_send", "measure", { "samples": ["!=", [{ "level": "INFO" }]] }]
```

```json
["expect_send", "measure", { "samples": ["contains", [{ "level": "FAULT", "value": ["~=", 40, 0.1] }, { "level": "WARN", "value": [">=", 30] }]] }]
```

```json
["expect_send", "measure", { "samples": ["not_contains", [{ "level": "INFO" }]] }]
```

```json
["expect_send", "measure", { "matrix": [[1, 2], [3]] }]
```

```json
["expect_send", "measure", { "groups": ["=", [{ "limits": [{ "level": "WARN", "value": [">=", 30] }] }]] }]
```

```json
["expect_send", "measure", { "rows": ["contains", [[1, 2], ["=", [3, 4]]]] }]
```

### 5.3 `expect_send`

Syntaxe :

```json
["expect_send", topic, expected]
```

Vérifie immédiatement que le système a déjà envoyé, sur le topic spécifié, un message correspondant aux données attendues. Cette vérification ne patiente pas et ne fait pas avancer le temps. Lorsqu'un délai est nécessaire, `sleep_ms` est placé avant la vérification.

Exemple :

```json
["expect_send", "response", { "status": "OK" }]
```

La vérification échoue si aucun message correspondant n'a été envoyé, ou si les données ne correspondent pas aux attentes.

### 5.4 `expect_not_send`

Syntaxe :

```json
["expect_not_send", topic]
```

Vérifie immédiatement qu'aucun message du topic spécifié n'a été envoyé depuis le dernier `reset_expect`. Cette vérification ne patiente pas et ne fait pas avancer le temps.

Exemple :

```json
[["reset_expect"], ["sleep_ms", 100], ["expect_not_send", "error"]]
```

### 5.5 `periodic_expect_send`

Syntaxe :

```json
["periodic_expect_send", period_ms, topic, expected]
```

```json
["periodic_expect_send", "stop", topic]
```

Arme ou arrête une répétition, puis se termine. L'étape ne vérifie rien et ne fait pas avancer le temps.

`period_ms` est un entier de millisecondes, strictement positif. Les occurrences rejouent `expect_send` avec le même topic et les mêmes attentes, à chaque période, lorsque le temps avance. Un envoi ne compte que pour une occurrence.

`"stop"` arrête la répétition de ce topic. Sans `"stop"`, la répétition dure jusqu'à la fin du test. Un nouvel armement du même topic remplace la répétition précédente. `reset_expect` ne l'arrête pas. `periodic_receive` et `periodic_expect_not_send` sur le même topic restent d'autres répétitions.

Exemple :

```json
["periodic_expect_send", 100, "state", { "status": "RUNNING" }]
```

```json
["periodic_expect_send", "stop", "state"]
```

### 5.6 `periodic_expect_not_send`

Syntaxe :

```json
["periodic_expect_not_send", period_ms, topic]
```

```json
["periodic_expect_not_send", "stop", topic]
```

Arme ou arrête une répétition, puis se termine. L'étape ne vérifie rien et ne fait pas avancer le temps.

`period_ms` est un entier de millisecondes, strictement positif. Les occurrences rejouent `expect_not_send` pour ce topic, à chaque période, lorsque le temps avance. Le message enregistré reste en place : un envoi qui fait échouer une occurrence le fera encore à la suivante.

`"stop"` arrête la répétition de ce topic. Sans `"stop"`, la répétition dure jusqu'à la fin du test. Un nouvel armement du même topic remplace la répétition précédente. `reset_expect` ne l'arrête pas. `periodic_receive` et `periodic_expect_send` sur le même topic restent d'autres répétitions.

Exemple :

```json
["periodic_expect_not_send", 100, "error"]
```

```json
["periodic_expect_not_send", "stop", "error"]
```

## 6. Temps

Le champ `use_virtual_time` de la suite s'applique à tous ses tests.

- Lorsque `use_virtual_time` vaut `true`, `sleep_ms` avance le temps sans attendre. Les événements au même instant sont traités de façon déterministe.
- Lorsque `use_virtual_time` vaut `false`, `sleep_ms` attend ce nombre de millisecondes en temps réel, puis traite les événements dus.

### 6.1 `sleep_ms`

Syntaxe :

```json
["sleep_ms", milliseconds]
```

Fait avancer le temps du nombre de millisecondes indiqué, selon `use_virtual_time`, et traite les événements programmés pendant cet intervalle.

Exemple :

```json
[
	["receive", "cmd", { "value": "START" }],
	["sleep_ms", 100],
	["expect_send", "state", { "status": "RUNNING" }]
]
```

Si une réponse dépend d'un délai, `sleep_ms` doit être exécuté avant la vérification.

## 7. Point de référence des vérifications

### 7.1 `reset_expect`

Syntaxe :

```json
["reset_expect"]
```

Définit un nouveau point de référence pour `expect_not_send`. Cette opération :

- Ne réinitialise pas l'état du système.
- Efface les envois enregistrés.
- Ne fait pas avancer le temps et ne le remet pas à zéro.
- N'arrête pas une répétition de `periodic_receive`, de `periodic_expect_send` ou de `periodic_expect_not_send`.

Exemple :

```json
{
	"name": "Vérification de l'arrêt",
	"steps": [
		["receive", "state", { "status": "RUNNING" }],
		["sleep_ms", 100],
		["reset_expect"],
		["receive", "cmd", { "value": "STOP" }],
		["sleep_ms", 100],
		["expect_not_send", "error"]
	]
}
```

La vérification négative ignore les messages envoyés avant le dernier `reset_expect`.

## 8. Règles d'exécution

Les étapes d'un test s'exécutent selon les règles suivantes :

1. Les étapes d'un test s'exécutent dans l'ordre où elles apparaissent.
2. Chaque étape se termine avant le début de la suivante.
3. Une vérification qui échoue interrompt le test.
4. `receive` simule la réception de données par le système.
5. `sleep_ms` fait avancer le temps et traite les événements de manière déterministe.
6. `expect_send` vérifie immédiatement qu'un message correspondant a déjà été envoyé.
7. `expect_not_send` vérifie immédiatement l'absence de message du topic depuis le dernier `reset_expect`.
8. `periodic_receive` arme ou arrête une réception répétée. Chaque occurrence simule une réception.
9. `periodic_expect_send` arme ou arrête une vérification répétée. Chaque occurrence vérifie un envoi, et cet envoi ne compte qu'une fois.
10. `periodic_expect_not_send` arme ou arrête une vérification d'absence répétée. Chaque occurrence vérifie qu'aucun message n'a été envoyé, et le message enregistré reste en place.
11. En cas d'échec, le test indique le test et l'étape en échec, les données attendues et réelles lorsqu'elles sont disponibles, ainsi que la raison de l'échec.

## 9. Exemple complet

```json
{
	"name": "Suite de démarrage et d'arrêt",
	"use_virtual_time": true,
	"tests": [
		{
			"name": "Démarrage du dispositif",
			"steps": [
				["reset_expect"],
				["receive", "cmd", { "$comment": "Ordre de démarrage", "value": "START" }],
				["sleep_ms", 100],
				["expect_send", "response", { "$comment": "Le dispositif a démarré", "status": "OK" }]
			]
		},
		{
			"name": "Arrêt du dispositif",
			"steps": [["reset_expect"], ["receive", "cmd", { "value": "STOP" }], ["sleep_ms", 100], ["expect_not_send", "error"]]
		}
	]
}
```

## 10. Règles d'écriture

Une suite est invalide lorsque :

- un champ est absent ;
- un mot-clé est inconnu ;
- le nombre d'arguments d'une étape est incorrect ;
- un opérateur de comparaison est invalide ;
- un type de valeur est incompatible ;
- `$comment` n'est pas une chaîne ;
- une liste imbriquée utilise `!=`, `contains` ou `not_contains` ;
- la période d'un `periodic_receive`, d'un `periodic_expect_send` ou d'un `periodic_expect_not_send` n'est ni un entier strictement positif ni `"stop"` ;
- `"stop"` ne correspond à aucune répétition active de ce mot-clé pour ce topic ;
- `config_override` est présent et n'est pas un objet ;
- une liste CAN est vide, contient un élément qui n'est pas un objet, ou nomme des `pgn` différents ;
- en réception, deux éléments d'une liste CAN occupent des bits qui se chevauchent.

Un champ ou un sous-champ absent de `config_override` reste valide.

## 11. Cas particuliers

Cette section décrit les écritures qui s'écartent des règles générales.

### 11.1 Messages CAN

Un message CAN s'écrit par un objet, ou par une liste non vide de ces objets. `pgn` est le nom d'un énumérateur de `T_PgnType`, par exemple `"P_578"`. `data`, lorsqu'il est présent, est la valeur du signal, avant `resolution` et `offset`. Ce champ est un nombre ou une chaîne. Dans une liste, chaque élément nomme le même `pgn`.

| Champ        | Type             | Description                                                                      |
| ------------ | ---------------- | -------------------------------------------------------------------------------- |
| `pgn`        | chaîne           | Nom de l'énumérateur. Requis.                                                    |
| `data`       | nombre ou chaîne | Nombre du signal, ou suite de bits `0`, `1` et espaces. Optionnel.              |
| `start_bit`  | nombre           | Bit de départ, de 0 à 63. Requis si `data` est présent.                          |
| `bit_count`  | nombre           | Largeur du signal, de 1 à 64. Requis si `data` est un nombre.                    |
| `resolution` | nombre           | Diviseur après soustraction de `offset`. Défaut 1, différent de 0. Avec `data`. |
| `offset`     | nombre           | Soustrait avant la division par `resolution`. Défaut 0. Seulement avec `data`.  |

Un nombre entier est positif ou nul, au plus 2^53 - 1, et strictement inférieur à 2^bit_count. Un nombre non entier n'est pas borné par `bit_count`. Une chaîne ne contient que `0`, `1` et des espaces. Les espaces ne comptent pas. Le caractère de gauche est le bit de poids fort. Sans `bit_count`, la largeur est la longueur de cette chaîne. Avec `bit_count`, la chaîne ne peut pas être plus longue. `start_bit` plus `bit_count` ne dépasse pas 64. `"1011"` et `11` sont le même entier lorsque `bit_count` vaut 4.

Le champ `$comment` reste admis. Il documente l'objet et n'est pas un champ du message. Dans une liste, chaque élément peut porter son `$comment`.

`receive`, `expect_send` et l'armement de `periodic_receive` et de `periodic_expect_send` gardent leur syntaxe. L'objet CAN, ou la liste d'objets CAN, est l'argument de données.

Sans `data`, `start_bit`, `bit_count`, `resolution` et `offset` sont interdits. `receive` n'écrit pas de valeur. `expect_send` ne vérifie pas de valeur. Seul `pgn` est lu.

Avec `data`, la valeur est ce nombre moins `offset`, divisé par `resolution`. Une chaîne de bits est arrondie à l'entier le plus proche, puis placée à `start_bit`. `expect_send` relit cette fenêtre entière et la compare à la même valeur arrondie. Un nombre entier sans `resolution` ni `offset` est placé tel quel. Tout autre nombre reste flottant : `receive` arrondit seulement en écrivant le `uint64_t`, et `expect_send` compare les deux côtés sans arrondir. `resolution` et `offset`, lorsqu'ils ne sont pas les valeurs par défaut, s'appliquent aux deux côtés.

```json
["receive", "can_cmd", { "pgn": "P_578", "start_bit": 4, "bit_count": 4, "data": 11 }]
```

```json
["receive", "can_cmd", { "pgn": "P_578", "start_bit": 4, "data": "1011" }]
```

`receive` écrit `pgn` en valeur exacte. Une chaîne de bits est un motif exact. Un nombre est exact. `resolution` et `offset`, lorsqu'ils sont écrits, sont des nombres exacts, et `resolution` n'est pas nul.

Dans une liste, `receive` écrit le `pgn` commun une fois. Le champ `data` du message est l'OU bit à bit des valeurs de chaque élément qui porte un `data`. Un élément sans `data` n'écrit pas de bits. Si aucun élément n'a de `data`, `data` n'est pas écrit. Deux fenêtres ne peuvent pas se chevaucher.

```json
["receive", "can_cmd", [{ "pgn": "P_578", "start_bit": 0, "bit_count": 4, "data": 5 }, { "pgn": "P_578", "start_bit": 4, "data": "1011" }]]
```

```json
["expect_send", "can_state", { "pgn": "P_578", "start_bit": 4, "bit_count": 4, "data": [">=", 11] }]
```

```json
["expect_send", "can_state", { "pgn": "P_578", "start_bit": 4, "data": [">=", "1011"] }]
```

`expect_send` accepte sur `pgn` et `data` les opérateurs de comparaison de la section 5.2.1. `start_bit`, `bit_count`, `resolution` et `offset` ne sont pas des opérateurs.

Dans une liste, `expect_send` trouve la trame par le `pgn` commun et le compare une fois. Chaque élément qui porte un `data` est relu dans sa fenêtre et comparé à part.

```json
["expect_send", "can_state", [{ "pgn": "P_578", "start_bit": 0, "bit_count": 4, "data": [">=", 5] }, { "pgn": "P_578", "start_bit": 4, "data": ["~=", "1011", 0] }]]
```

```json
["receive", "can_cmd", { "pgn": "P_578" }]
```

Pour un message CAN, `expect_not_send` et `periodic_expect_not_send` prennent un objet en paramètre supplémentaire. Les formes générales restent `["expect_not_send", topic]` et `["periodic_expect_not_send", period_ms | "stop", topic]`.

```json
["expect_not_send", "can_state", { "pgn": "P_48545" }]
```

```json
["periodic_expect_not_send", 100, "can_state", { "pgn": "P_48545" }]
```

```json
["periodic_expect_not_send", "stop", "can_state", { "pgn": "P_48545" }]
```

Cet objet ne contient que `pgn`. La vérification porte sur la trame nommée, et non sur l'ensemble du topic. Elle s'appuie sur le dernier `reset_expect`. `expect_not_send` reste immédiat. `periodic_expect_not_send` rejoue cette absence à chaque période, et `"stop"` reprend le même objet. Le message enregistré n'est pas retiré.

Pour un topic CAN, `"stop"` de `periodic_receive` et de `periodic_expect_send` prend un objet. Les formes générales restent `["periodic_receive", "stop", topic]` et `["periodic_expect_send", "stop", topic]`.

```json
["periodic_receive", "stop", "can_cmd", { "pgn": "P_578" }]
```

```json
["periodic_expect_send", "stop", "can_state", { "pgn": "P_578" }]
```

Cet objet ne contient que `pgn`. Il désigne la trame dont la répétition s'arrête.
