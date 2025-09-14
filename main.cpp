/* Jenova C++ Node Base Script (Meteora) */

// Godot SDK
#include <Godot/godot.hpp>
#include <Godot/classes/node.hpp>
#include <Godot/classes/node2d.hpp>
#include <Godot/classes/character_body2d.hpp>
#include <Godot/variant/variant.hpp>
#include <Godot/classes/resource_loader.hpp>
#include <Godot/classes/packed_scene.hpp>
#include <Godot/classes/tile_map_layer.hpp>
#include <Godot/classes/a_star2d.hpp>
#include "NestedExtension.hpp"
// Namespaces
using namespace godot;
using namespace jenova::sdk;



// Self Instance
Node2D* self = nullptr;
// Jenova Script Block Start
JENOVA_SCRIPT_BEGIN
Node2D* _currentLevel = nullptr;
TileMapLayer* _tileMapLayer = nullptr;
Node* _player = nullptr;
AStar2D* _astar = nullptr;
Vector2i _targetPosition = Vector2i(35, 17);
Array* _players = nullptr;
NestedExtension* _nestedExtension = nullptr; // Referencia a tu NestedExtension
// Routines
void OnAwake(Caller* instance)
{
	// Called When Node Enters Scene Tree
	self = GetSelf<Node2D>(instance);
}


void OnDestroy(Caller* instance)
{
	// Called When Node Exits Scene Tree
	if (_astar) {
		memdelete(_astar);
		_astar = nullptr;
	}
	self = nullptr;
}

void OnReady(Caller* instance)
{

	Node* self_node = GetSelf<Node>(instance);
	// Instanciar tu NestedExtension y guardar referencia
	_nestedExtension = memnew(NestedExtension);
	self_node->add_child(_nestedExtension);

	Output("on ready entrado");

	// Cargar escena
	Ref<PackedScene> nivelScene = ResourceLoader::get_singleton()->load("res://nivel.tscn");
	if (nivelScene.is_valid()) {
		_currentLevel = Object::cast_to<Node2D>(nivelScene->instantiate());
		GetSelf<Node>(instance)->add_child(_currentLevel);

		// Esperar un frame para que todos los nodos estén completamente listos
		GetSelf<Node>(instance)->call_deferred("call", "DelayedSetup");
	}
	else {
		Output("Error al cargar escena");
	}
}

void BuildAStarGrid(Caller* instance)
{
	if (!_tileMapLayer) return;

	_astar = memnew(AStar2D);

	// Obtener los límites del tilemap
	Rect2i usedRect = _tileMapLayer->get_used_rect();

	// Agregar todos los puntos válidos al A*
	for (int y = usedRect.position.y; y < usedRect.position.y + usedRect.size.y; y++) {
		for (int x = usedRect.position.x; x < usedRect.position.x + usedRect.size.x; x++) {
			Vector2i cellPos(x, y);

			// Verificar si la celda es transitable (puedes ajustar esta condición)
			if (_tileMapLayer->get_cell_source_id(cellPos) != -1) {
				int pointId = _astar->get_available_point_id();
				_astar->add_point(pointId, Vector2(x, y));

				// Conectar con celdas adyacentes
				Vector2i neighbors[] = {
					Vector2i(x - 1, y), // izquierda
					Vector2i(x + 1, y), // derecha
					Vector2i(x, y - 1), // arriba
					Vector2i(x, y + 1)  // abajo
				};

				for (int i = 0; i < 4; i++) {
					Vector2i neighborPos = neighbors[i];
					if (_tileMapLayer->get_cell_source_id(neighborPos) != -1) {
						int neighborId = _astar->get_closest_point(Vector2(neighborPos.x, neighborPos.y));
						if (neighborId != -1 && _astar->has_point(neighborId)) {
							_astar->connect_points(pointId, neighborId);
						}
					}
				}
			}
		}
	}
}


void DelayedSetup(Caller* instance)
{
	_tileMapLayer = Object::cast_to<TileMapLayer>(_currentLevel->get_node_or_null("Layer"));
	if (!_tileMapLayer) {
		Output("❌ No se encontró el TileMapLayer");
		return;
	}

	Output("✅ Layer encontrado, construyendo grid A*");
	BuildAStarGrid(instance);

	if (!_players) {
		_players = memnew(Array);
		Output("📦 Array _players creado");
	}

	int child_count = _currentLevel->get_child_count();
	Output("🔎 Hijos encontrados en _currentLevel: %i", child_count);

	// Detectar todos los CharacterBody2D hijos
	for (int i = 0; i < child_count; i++) {
		Node* node = _currentLevel->get_child(i);
		if (!node) continue;

		Output("👉 Hijo %i nombre= %s", i, GetCStr(node->get_name()));

		if (node->is_class("CharacterBody2D")) {
			_players->append(node); // guardamos Node*
			Output("   ✅ Jugador agregado: %s", GetCStr(node->get_name()));
		}
	}

	Output("📊 Total jugadores detectados: %i", int(_players->size()));

	// Generar caminos para cada jugador (versión robusta)
	for (int i = 0; i < _players->size(); i++) {
		Variant v = (*_players)[i];

		// Log tipo Variant para depuración
		Output("DEBUG: Variant tipo para index %i = %i", i, (int)v.get_type());

		// Asegurarnos de que el Variant contiene un objeto
		if (v.get_type() != Variant::OBJECT) {
			Output("PLAYER VACIO: elemento %i no es OBJECT (type=%i)", i, (int)v.get_type());
			continue;
		}

		// Primero obtener Node* desde el Variant
		Node* node_from_var = Object::cast_to<Node>(v);
		if (!node_from_var) {
			Output("PLAYER VACIO: Object::cast_to<Node> devolvió nullptr para el indice %i", i);
			continue;
		}

		// Log de la clase real del nodo (útil para verificar scripts personalizados)
		String clase = node_from_var->get_class();
		Output("DEBUG: clase real del nodo indice %i = %s", i, clase.ascii().get_data());

		// Finalmente castear a CharacterBody2D
		// Forzar casteo si la clase reportada es CharacterBody2D
		CharacterBody2D* player = nullptr;
		if (node_from_var->is_class("CharacterBody2D")) {
			player = reinterpret_cast<CharacterBody2D*>(node_from_var);
		}

		if (!player) {
			Output("PLAYER VACIO (falló casteo manual) indice %i, clase=%s", i, clase.ascii().get_data());
			continue;
		}


		// --- tu lógica de pathfinding ---
		Vector2i startPos = _tileMapLayer->local_to_map(player->get_position());
		Vector2i endPos   = Vector2i(32 - i, 14 - i);

		Output("🧭 Generando path para %s desde %i,%i hasta %i,%i",
			GetCStr(player->get_name()), startPos.x, startPos.y, endPos.x, endPos.y);

		int startId = _astar->get_closest_point(Vector2(startPos.x, startPos.y));
		int endId   = _astar->get_closest_point(Vector2(endPos.x, endPos.y));

		if (!_astar->has_point(startId) || !_astar->has_point(endId)) {
			Output("❌ start/end point no válidos (startId=%i,endId=%i)", startId, endId);
			continue;
		}

		PackedVector2Array path = _astar->get_point_path(startId, endId);

		if (path.size() > 0) {
			Output("✅ Path encontrado con %i puntos", (int)path.size());
			_nestedExtension->IniciarMovimientoPorCamino(player, path);
			//player->call("IniciarMovimientoPorCamino", path);
		} else {
			Output("❌ Path vacío para %s", GetCStr(player->get_name()));
		}
	}
}






void OnProcess(Caller* instance, double _delta)
{
	// Called On Every Frame
}

// Jenova Script Block End
JENOVA_SCRIPT_END
