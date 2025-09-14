/* Jenova C++ Node Base Script (Meteora) */

// Godot SDK
#include <Godot/godot.hpp>
#include <Godot/classes/node.hpp>
#include <Godot/classes/node2d.hpp>
#include <Godot/classes/character_body2d.hpp>
#include <Godot/classes/tile_map_layer.hpp>
#include <Godot/variant/packed_vector2_array.hpp>

// Namespaces
using namespace godot;
using namespace jenova::sdk;

// Jenova Script Block Start
JENOVA_SCRIPT_BEGIN

// ----------- FUNCIONES AUXILIARES -----------
void set_player_position(CharacterBody2D* self, const Vector2i& cell_pos) {
	Variant layerVar = self->get_meta("tileMapLayer");
	if (layerVar.get_type() != Variant::OBJECT) return;

	TileMapLayer* layer = Object::cast_to<TileMapLayer>(layerVar);
	if (!layer) return;

	Vector2 world_position = layer->map_to_local(cell_pos);
	self->set_position(world_position);
	self->set_meta("gridPosition", cell_pos);
}

// ----------- RUTINAS PRINCIPALES -----------

void OnAwake(Caller* instance) {
	CharacterBody2D* self = GetSelf<CharacterBody2D>(instance);

	// Inicializar estado único por instancia
	self->set_meta("caminoActual", PackedVector2Array());
	self->set_meta("indiceCaminoActual", 0);
	self->set_meta("velocidadMovimiento", 1.0);
	self->set_meta("moviendose", false);
	self->set_meta("gridPosition", Vector2i(0, 0));
	self->set_meta("tileMapLayer", Variant());
}

void OnReady(Caller* instance) {
	CharacterBody2D* self = GetSelf<CharacterBody2D>(instance);

	// Buscar el TileMapLayer en el padre
	Node* parent = self->get_parent();
	if (parent) {
		TileMapLayer* layer = Object::cast_to<TileMapLayer>(parent->get_node_or_null("Layer"));
		if (layer) {
			self->set_meta("tileMapLayer", layer);
			Output("TileMapLayer encontrado en CharacterBody2D");
		} else {
			Output("No se encontró TileMapLayer en CharacterBody2D");
		}
	}
}

void OnProcess(Caller* instance, double delta) {
	CharacterBody2D* self = GetSelf<CharacterBody2D>(instance);

	bool moviendose = (bool)self->get_meta("moviendose");
	PackedVector2Array camino = self->get_meta("caminoActual");
	int indice = (int)self->get_meta("indiceCaminoActual");

	if (!moviendose || camino.size() == 0 || indice >= camino.size()) return;

	Variant layerVar = self->get_meta("tileMapLayer");
	if (layerVar.get_type() != Variant::OBJECT) return;
	TileMapLayer* layer = Object::cast_to<TileMapLayer>(layerVar);

	Vector2 posicionActual = self->get_position();
	Vector2 puntoObjetivo = camino[indice];
	Vector2 objetivo = layer->map_to_local(Vector2i(puntoObjetivo.x, puntoObjetivo.y));

	Vector2 direccion = (objetivo - posicionActual).normalized();
	float distancia = posicionActual.distance_to(objetivo);
	float velocidadPixel = (double)self->get_meta("velocidadMovimiento") * 64.0;

	if (distancia < 5.0f) {
		// Llegó a la celda objetivo
		self->set_position(objetivo);
		indice++;
		self->set_meta("indiceCaminoActual", indice);

		if (indice >= camino.size()) {
			self->set_meta("moviendose", false);
			self->set_meta("gridPosition", Vector2i(puntoObjetivo.x, puntoObjetivo.y));
			Output("Llegado al destino final");
		}
	} else {
		Vector2 movimiento = direccion * velocidadPixel * delta;
		if (movimiento.length() > distancia) movimiento = direccion * distancia;
		self->set_position(posicionActual + movimiento);
	}
}

// ----------- MÉTODOS EXPUESTOS -----------

// Fijar posición inicial desde fuera
void SetGridPositionExternamente(Caller* instance, const Vector2i& newGridPosition) {
	CharacterBody2D* self = GetSelf<CharacterBody2D>(instance);

	// Reasignar tilemap si no está
	Variant layerVar = self->get_meta("tileMapLayer");
	if (layerVar.get_type() != Variant::OBJECT) {
		Node* parent = self->get_parent();
		if (parent) {
			TileMapLayer* layer = Object::cast_to<TileMapLayer>(parent->get_node_or_null("Layer"));
			if (layer) self->set_meta("tileMapLayer", layer);
		}
	}
 
	set_player_position(self, newGridPosition);
}


// Jenova Script Block End
JENOVA_SCRIPT_END
