# C-ENG-RUN

`Engine → Runtime` - `engine-to-runtime.fifo` - v1

L'Engine ne parle jamais directement aux bots. Il confie au Runtime, pour chaque bot, le message à lui transmettre. Le Runtime le transmet tel quel, sans le lire, puis rapporte les réponses à l'Engine.

| Message | Rôle | Réponse attendue |
| --- | --- | --- |
| [`GAME_START`](#game_start) | Message de démarrage de chaque bot | État de démarrage des bots |
| [`TURN_STATE`](#turn_state) | Vue du tour de chaque robot en jeu | Réponses des bots |
| [`GAME_END`](#game_end) | Fin du match | Bots arrêtés |

L'Engine attend la réponse du Runtime avant d'envoyer le message suivant.

---

## GAME_START

```json
{
  "type": "GAME_START",
  "protocolVersion": 1,
  "matchId": "ch01-m007",
  "bots": [
    {
      "robotId": "red-1",
        "content": {"type": "GAME_START", "robotId": "red-1", "...": "..."}
    },
    {
      "robotId": "red-2",
      "content": {"type": "GAME_START", "robotId": "red-2", "...": "..."}
    }
  ]
}
```

| Champ | Type | Req. | Description |
| --- | --- | --- | --- |
| `type` | string | ✓ | `GAME_START` |
| `protocolVersion` | int | ✓ | `1` |
| `matchId` | id | ✓ | Voir `Conventions` |
| `bots[]` | array | ✓ | Un élément par robot du match |
| `bots[].robotId` | id | ✓ | Voir `Conventions` |
| `bots[].content` | object | ✓ | Message à transmettre au bot de ce robot. Son contenu est décrit pour les auteurs de bots dans `C-RUN-BOT` |

`content` contient tout ce que le bot doit savoir du match : sa graine, l'arène, sa base, les équipes et les paramètres de jeu. Détail dans `C-RUN-BOT`.

---

<div style="page-break-after: always;"></div>

## TURN_STATE

```json
{
  "type": "TURN_STATE",
  "protocolVersion": 1,
  "matchId": "ch01-m007",
  "turn": 12,
  "bots": [
    {"robotId": "red-1", "content": {"type": "TURN_STATE", "turn": 12, "...": "..."}}
  ]
}
```

| Champ | Type | Req. | Description |
| --- | --- | --- | --- |
| `type` | string | ✓ | `TURN_STATE` |
| `protocolVersion` | int | ✓ | `1` |
| `matchId` | id | ✓ | |
| `turn` | int ≥ 1 | ✓ | Numéro du tour, repris dans la réponse du Runtime |
| `bots[]` | array | ✓ | Uniquement les robots encore en jeu |
| `bots[].robotId` | id | ✓ | |
| `bots[].content` | object | ✓ | Message à transmettre au bot de ce robot (`C-RUN-BOT`) |

---

## GAME_END

```json
{
  "type": "GAME_END",
  "protocolVersion": 1,
  "matchId": "ch01-m007"
}
```

| Champ | Type | Req. | Description |
| --- | --- | --- | --- |
| `type` | string | ✓ | `GAME_END` |
| `protocolVersion` | int | ✓ | `1` |
| `matchId` | id | ✓ | |

Envoyé à la fin du match, y compris quand l'Engine l'abandonne. Le Runtime arrête alors tous les bots du match.

---

## Erreurs

| Cas | Réaction du Runtime |
| --- | --- |
| La League n'a pas demandé au Runtime de lancer les bots de ce match | Match abandonné, motif `PREPARATION_TIMEOUT` |
| `TURN_STATE` reçu avant que le Runtime ait rendu l'état de démarrage | Match abandonné, motif `PROTOCOL_ERROR` |
| `robotId` qui ne fait pas partie du match | Match abandonné, motif `PROTOCOL_ERROR` |
| Robot dont le bot n'a pas démarré ou a été arrêté | Pas d'abandon : le Runtime répond pour ce robot qu'il est mort (`DEAD`) |