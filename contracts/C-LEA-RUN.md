# C-LEA-RUN

`League → Runtime` - `league-to-runtime.fifo` - v1

La League demande au Runtime de lancer les bots d'un match ou d'une admission. En parallèle, elle confie le match lui-même à l'Engine.

Le Runtime ne répond pas à la League. Il rend compte du lancement à l'Engine, qui le reporte dans le résultat du match envoyé à la League.

| Message | Rôle |
| --- | --- |
| [`LAUNCH_ORDER`](#launch_order) | Lance les bots d'un match |

---

## LAUNCH_ORDER

```json
{
  "type": "LAUNCH_ORDER",
  "protocolVersion": 1,
  "matchId": "ch01-m007",
  "bots": [
    {"robotId": "red-1", "path": "/bots/red/miner.py"},
    {"robotId": "red-2", "path": "/bots/red/hunter"},
    {"robotId": "blue-1", "path": "/bots/blue/greedy1.js"},
    {"robotId": "blue-2", "path": "/bots/blue/greedy2.js"}
  ],
  "limits": {"startTimeoutMs": 3000, "turnTimeoutMs": 500, "memoryLimitMib": 128, "maxOutputBytes": 1024}
}
```

### Champs

| Champ | Type | Req. | Description |
| --- | --- | --- | --- |
| `type` | string | ✓ | `LAUNCH_ORDER` |
| `protocolVersion` | int | ✓ | `1` |
| `matchId` | id | ✓ | Le même que dans le match envoyé à l'Engine |
| `bots[]` | array | ✓ | ≥ 1, un élément par robot |
| `bots[].robotId` | id | ✓ | Le même que dans le match envoyé à l'Engine |
| `bots[].path` | string | ✓ | Chemin absolu d'un exécutable |
| `limits` | object | | Limites appliquées à chaque bot |
| `limits.startTimeoutMs` | int | | Délai pour démarrer |
| `limits.turnTimeoutMs` | int | | Délai pour répondre à un tour |
| `limits.memoryLimitMib` | int | | Mémoire maximale |
| `limits.maxOutputBytes` | int | | Taille maximale d'une réponse |

Les limites font partie des règles d'un championnat : elles s'appliquent à tous les bots, et doivent être les mêmes à l'admission et pendant les matchs. Elles sont donc décrites avec le championnat, côté League.

Une limite absente ou égale à `0` prend la valeur par défaut de la configuration du Runtime.

### Règles

| Élément | Règle |
| --- | --- |
| `matchId` | Nouveau à chaque match, y compris pour une relance |
| `path` | Fichier exécutable, lancé sans argument. |
| Nombre de matchs | Un seul à la fois |

### Erreurs

| Cas | Réaction du Runtime |
| --- | --- |
| Message illisible, incomplet ou trop grand | Rejeté, journalisé |
| `bots` vide ou `robotId` en double | Ordre entier rejeté |
| `matchId` déjà reçu depuis le lancement du Runtime | Rejeté |
| Ordre reçu pendant un autre match | Rejeté, le match en cours continue |
| Un bot ne peut pas être lancé | Les autres sont lancés. L'échec est signalé à l'Engine |