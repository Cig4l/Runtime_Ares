# C-RUN-ENG

`Runtime → Engine` - `runtime-to-engine.fifo` - v1

Le Runtime rend compte à l'Engine de ce qu'ont fait les bots, en réponse à chacun de ses messages : démarrage, tour, fin de match.

| Message | Répond à | Rôle |
| --- | --- | --- |
| [`START_REPORT`](#start_report) | Messages de démarrage des bots | Dit quels bots sont prêts |
| [`TURN_RESULT`](#turn_result) | Un tour | Réponses des bots |
| [`END_REPORT`](#end_report) | Fin du match | Bots arrêtés, Runtime prêt pour un nouveau match |
| [`MATCH_ABORTED`](#match_aborted) | — | Le Runtime ne peut pas continuer le match |

---

## START_REPORT

```json
{
  "type": "START_REPORT",
  "protocolVersion": 1,
  "matchId": "ch01-m007",
  "bots": [
    {"robotId": "red-1", "status": "READY"},
    {"robotId": "red-2", "status": "READY"},
    {"robotId": "blue-1", "status": "READY"},
    {"robotId": "blue-2", "status": "FAILED_TO_START"}
  ]
}
```

| Champ | Type | Req. | Description |
| --- | --- | --- | --- |
| `type` | string | ✓ | `START_REPORT` |
| `protocolVersion` | int | ✓ | `1` |
| `matchId` | id | ✓ | Voir `Conventions` |
| `bots[]` | array | ✓ | Un élément par robot du match |
| `bots[].robotId` | id | ✓ | Voir `Conventions` |
| `bots[].status` | enum | ✓ | `READY` : prêt. `FAILED_TO_START` : lancement impossible ou arrêt pendant le démarrage. `START_TIMEOUT` : pas prêt dans le délai de démarrage |

Un bot qui n'a pas démarré n'arrête pas le match : son robot est `DEAD` pour tous les tours.

---

## TURN_RESULT

```json
{
  "type": "TURN_RESULT",
  "protocolVersion": 1,
  "matchId": "ch01-m007",
  "turn": 12,
  "bots": [
    {"robotId": "red-1", "status": "ANSWERED", "content": {"turn": 12, "action": "MOVE", "param": 1.5708}},
    {"robotId": "red-2", "status": "INVALID_RESPONSE", "content":null},
    {"robotId": "blue-1", "status": "TIMEOUT", "content":null},
    {"robotId": "blue-2", "status": "DEAD", "content":null}
  ]
}
```

| Champ | Type | Req. | Description |
| --- | --- | --- | --- |
| `type` | string | ✓ | `TURN_RESULT` |
| `protocolVersion` | int | ✓ | `1` |
| `matchId` | id | ✓ | |
| `turn` | int | ✓ | Le même que dans le tour envoyé par l'Engine |
| `bots[]` | array | ✓ | Un élément par robot du tour |
| `bots[].robotId` | id | ✓ | |
| `bots[].status` | enum | ✓ | Voir ci-dessous |
| `bots[].content` | object \| null | ✓ | Réponse du bot, telle qu'il l'a écrite. Son format est décrit pour les auteurs de bots dans `C-BOT-RUN` |

| `status` | Cas |
| --- | --- |
| `ANSWERED` | Le bot a répondu à ce tour, dans le délai, en JSON valide |
| `TIMEOUT` | Pas de réponse à ce tour dans le délai. Une réponse portant un autre tour ne compte pas. Le bot continue aux tours suivants |
| `INVALID_RESPONSE` | Réponse qui n'est pas du JSON valide, trop longue, ou sans numéro de tour. Le bot continue aux tours suivants |
| `DEAD` | Le bot ne joue plus : terminé, planté, arrêté pour dépassement de ses limites, ou jamais démarré. Définitif jusqu'à la fin du match |

---

## END_REPORT

```json
{
  "type": "END_REPORT",
  "protocolVersion": 1,
  "matchId": "ch01-m007"
}
```

| Champ | Type | Req. | Description |
| --- | --- | --- | --- |
| `type` | string | ✓ | `END_REPORT` |
| `protocolVersion` | int | ✓ | `1` |
| `matchId` | id | ✓ | |

Tous les bots du match sont arrêtés. Le Runtime se prépare pour le match suivant.

---

## MATCH_ABORTED

```json
{
  "type": "MATCH_ABORTED",
  "protocolVersion": 1,
  "matchId": "ch01-m007",
  "reason": "PROTOCOL_ERROR"
}
```

| Champ | Type | Req. | Description |
| --- | --- | --- | --- |
| `type` | string | ✓ | `MATCH_ABORTED` |
| `protocolVersion` | int | ✓ | `1` |
| `matchId` | id | ✓ | |
| `reason` | enum | ✓ | Voir ci-dessous |

| `reason` | Cas |
| --- | --- |
| `PROTOCOL_ERROR` | L'Engine a envoyé un message incohérent avec le déroulé du match |
| `PREPARATION_TIMEOUT` | Le match n'a pas pu être préparé à temps : les bots de ce match n'ont jamais été lancés |
| `INTERNAL_ERROR` | Erreur interne du Runtime |

Les bots sont arrêtés et le Runtime est prêt pour un nouveau match. `MATCH_ABORTED` remplace `END_REPORT` : aucun autre message ne suit pour ce match.

---

## Erreurs

| Cas | Réaction de l'Engine |
| --- | --- |
| `turn` différent du tour en cours | Message ignoré, journalisé |
| Robot du tour absent de la réponse | Traité comme `DEAD` |
| `robotId` inconnu | Entrée ignorée |
| `MATCH_ABORTED` reçu | Match abandonné |
| Le Runtime ne répond plus | Match abandonné |