# Timer

[English](README.md)

## Temps virtuel

```cpp
Timer timer;
timer.startVirtual();

timer.executeAt(std::chrono::milliseconds{100}, [] {
    // une fois, à t = 100 ms de temps virtuel
});

timer.sleep(std::chrono::milliseconds{100});
```

## 100 Hz en temps réel

```cpp
Timer timer;
timer.startReal();

timer.executeAt(std::chrono::milliseconds{10}, [] {
    // environ toutes les 10 ms, sur ce thread
});

timer.sleep(std::chrono::hours{24}); // bloque ici et fait tourner la callback
```

`Timer` avance un temps et, pendant `sleep`, exécute les callbacks enregistrées. Il ne possède aucun thread : tant que personne n'appelle `sleep`, rien ne part. Les callbacks s'exécutent sur le thread appelant.

Copie et déplacement sont interdits.

## Démarrage

Sans appel à `startVirtual` ou `startReal`, le minuteur reste inactif et `sleep` revient tout de suite.

- `startVirtual()` remet le temps à 0. `sleep` avance ce temps sans attendre.
- `startReal()` mémorise `steady_clock::now()`. `sleep` bloque le thread appelant avec `std::this_thread::sleep_for`.

`now()` renvoie le temps virtuel, ou la durée écoulée depuis `startReal`, en millisecondes.

## sleep

`sleep(duration)` est le seul moteur.

En temps virtuel, `virtual_now_` est incrémenté jusqu'à la cible, en s'arrêtant à chaque échéance. En temps réel, le thread dort par tranches jusqu'à l'échéance. À chaque échéance due, `sleep` lance les callbacks.

Une durée négative, ou un minuteur encore inactif, ne fait rien.

`sleep(duration, token)` reprend le même moteur. `CancellationToken::cancel()` demande à ce `sleep` de revenir. `cancelled()` est vrai après `cancel()`. Un second `cancel()` ne fait rien. Le drapeau reste levé. `cancel()` et `cancelled()` s'exécutent sur le même thread que `sleep`, en général depuis une callback. L'appelant possède le jeton, et celui-ci doit survivre à ce `sleep`. Copie et déplacement sont interdits.

`sleep` consulte le jeton entre les étapes existantes. Déjà annulé à l'entrée, il revient tout de suite : le temps virtuel n'avance pas, et le temps réel n'attend pas. En temps virtuel, `virtual_now_` reste à la dernière étape terminée. Une callback qui appelle `cancel()` termine d'abord le poll en cours. Les tâches déjà dues à l'instant courant partent encore avant la consultation suivante. En temps réel, l'annulation est vue après la tranche `sleep_for` en cours. Sans tâche planifiée, cette tranche peut durer le reste de la durée demandée.

```cpp
Timer::CancellationToken stop;
timer.executeOnceAt(std::chrono::milliseconds{100}, [&stop] {
    stop.cancel();
});
timer.sleep(std::chrono::milliseconds{500}, stop);
```

## Tâches

`executeAt(periode, callback)` enregistre une tâche. Elle devient due à `now() + periode`, puis à chaque multiple de sa période. Une période nulle ou négative devient 1 ms. Passer `bImmediateExecute` à `true` place cette première échéance à `now()` ; la callback s'exécute toujours seulement depuis `sleep`, et les suivantes restent espacées d'une période.

- `executeAt` garde le handle en interne. `executeAtEx(periode, callback)` renvoie `std::unique_ptr<TaskHandle>`. Détruire ce pointeur, ou appeler `release()`, retire la callback. Ignorer le retour détruit le temporaire à la fin de l'instruction, donc retire la callback tout de suite.
- Sur les deux fonctions, la surcharge `void()` ignore le handle. La surcharge `void(const TaskHandle&)` le reçoit : `release()` retire la tâche, un second appel ne fait rien, et le destructeur de `TaskHandle` appelle `release()`. Une lambda à un argument, comme `[](const auto&) {}`, choisit la surcharge avec handle. Un callable qui convient aux deux surcharges est ambigu.

`pause()` fige le compte à rebours de cette tâche. `sleep` continue les autres tâches et n'attend pas une tâche en pause. Un second `pause()` ne fait rien, donc l'instant figé ne bouge pas. `resume()` avance l'échéance du temps passé en pause, puis la tâche reprend avec le même temps restant. Le temps passé en pause ne part pas en rafale. `resume()` alors que la tâche tourne ne fait rien. Mettre en pause depuis la callback fige l'échéance suivante, car cette échéance a déjà été avancée d'une période. `paused()` n'est vrai que pendant la pause. Un handle libéré ignore `pause()` et `resume()`.

`executeAt` et `executeAtEx` n'appellent pas la callback. Seul un `sleep` qui atteint l'échéance le fait.

```cpp
auto tick = timer.executeAtEx(std::chrono::milliseconds{100}, [] {
    // toutes les 100 ms, tant que tick est vivant
});

timer.sleep(std::chrono::milliseconds{500});
tick->release(); // ou laisser tick sortir de portée
```

`executeOnceAt(periode, callback)` reprend la même échéance, y compris `bImmediateExecute`, puis s'arrête. Après le retour de la callback, ou si elle lance une exception, la tâche appelle `release()` et n'est plus planifiée. Un saut d'horloge ne déclenche pas de rafale supplémentaire.

`executeOnceAt` garde le handle en interne. `executeOnceAtEx(periode, callback)` renvoie `std::unique_ptr<TaskHandle>`. Conserver ce pointeur jusqu'à l'échéance ; le détruire plus tôt annule la tâche. Après l'unique exécution, `release()` détache le handle, donc le détruire ensuite ne fait rien. Ignorer le retour retire la callback tout de suite.

```cpp
timer.executeOnceAt(std::chrono::milliseconds{100}, [] {
    // une fois, à t = 100 ms
});
```

`std::this_thread::sleep_for` ne garantit pas un réveil exact. Sous Windows, la cadence réelle oscille autour de la période demandée. Si une callback dure plus longtemps que sa période, ou si l'horloge dépasse plusieurs périodes, les échéances en retard partent en rafale.

## Destruction

Aucune callback n'est appelée. Le destructeur de `Timer` détache chaque `TaskHandle` encore lié, puis détruit ses tâches : le destructeur du handle ne rappelle pas un minuteur déjà en cours de destruction. Un `unique_ptr<TaskHandle>` qui survivrait au `Timer` ne fait plus rien.
