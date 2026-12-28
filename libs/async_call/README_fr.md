# AsyncCall

## Description

AsyncCall est une **bibliothèque C++** qui **exécute un callable sur un thread d'arrière-plan**, un appel à la fois. L'appelant sonde avec `try_get()`. `F` ne prend aucun argument et doit renvoyer une valeur : `void` ne compile pas. Copie et déplacement sont interdits.

## Fonctionnalités

- Un thread de travail lancé par le constructeur et réutilisé pour les appels suivants
- `try_get()` non bloquant : `std::nullopt` tant que l'appel est inactif ou en cours, ou la valeur terminée
- Le premier `try_get()` arme `F` et ne voit jamais ce résultat
- Après une valeur consommée ou une exception relancée, le `try_get()` suivant relance `F`
- Les exceptions de `F` sont capturées sur le thread de travail et relancées sur le thread appelant
- Le destructeur arrête et joint le thread ; un `F` bloquant comme `std::getline` n'est pas annulé
- Contrairement à `std::async`, les appels suivants réutilisent le même thread

## Prérequis

- **C++17** ou plus récent
- Bibliothèque standard seulement (`condition_variable`, `exception`, `mutex`, `optional`, `thread`, `type_traits`, `utility`)
- En-tête seulement : inclure [`async_call.hpp`](async_call.hpp)

## Exemple

Contenu de [`example.cpp`](example.cpp) :

```cpp
#include "async_call.hpp"

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

int main()
{
	std::cout << "what is your name?\n";

	AsyncCall name([] {
		std::string text;
		std::getline(std::cin, text);
		return text;
	});

	while (true)
	{
		// returns at once: the name, or nothing while cin is still waiting
		if (auto text = name.try_get())
		{
			// name received; say hello and do not read another line
			std::cout << "Hello " << *text << '\n';
			break;
		}
		std::cout << "still waiting your name...\n";
		std::this_thread::sleep_for(std::chrono::seconds{3});
	}
}
```

**Sortie :**

```
what is your name?
still waiting your name...
Hello ada
```

L'écho du terminal n'est pas dans cette sortie. Une attente plus longue ajoute une ligne `still waiting your name...` toutes les 3 secondes.

Le constructeur lance le thread de travail, qui attend. Le premier `try_get()` arme la lecture de `std::cin` et renvoie `std::nullopt`, donc la boucle écrit `still waiting your name...` et dort 3 secondes. Le sondage qui obtient ensuite le nom ne relance pas `F`, et le `break` quitte la boucle, donc les messages d'attente s'arrêtent aussi. Entre la valeur consommée et le sondage suivant, le thread attend. Rien ne tourne.

Le nom est consommé avant la fin de `main`. Le destructeur arrête alors le thread sans lire une ligne de plus. Détruire `AsyncCall` pendant une lecture encore en cours bloque jusqu'au retour de `F`.

## Utilisation

### API

```cpp
// Type de retour de F. F doit être appelable sans argument et doit renvoyer une valeur.
using result_type = std::invoke_result_t<F>;

// Lance le thread de travail. F n'est pas appelée avant le premier try_get().
explicit AsyncCall(F function);

// Sondage non bloquant. Renvoie la valeur terminée, ou relance l'exception levée par F.
// Si rien n'est prêt, démarre un appel lorsqu'aucun n'est en cours et renvoie nullopt.
// Le premier appel arme F et ne voit jamais ce résultat. Consommer un résultat ne relance pas F.
// Une exception levée par F est capturée sur le thread de travail. Le try_get() qui consomme ce résultat
// la relance sur le thread appelant. Cet appel ne relance pas F. Le try_get() suivant le fait.
std::optional<result_type> call.try_get();

// Demande l'arrêt, réveille le thread de travail et le joint. Si F est en cours, attend qu'elle revienne.
// Un appel bloquant comme std::getline n'est pas annulé.
~AsyncCall();
```

### std::future

`AsyncCall` et `std::future` ont les mêmes fonctionnalités : récupérer le résultat sans bloquer, et relancer les exceptions sur le thread appelant.

**L'implémentation custom est imposée par une différence majeure : `std::async` crée un nouveau thread à chaque appel.**

Lorsque de nombreux appels sont prévus, AsyncCall convient mieux que `std::async`, parce qu'il réutilise un seul thread de travail au lieu d'ouvrir un nouveau thread à chaque appel.
