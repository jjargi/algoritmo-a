
/* Jenova C++ Nested Extension */

#include "NestedExtension.hpp"

void NestedExtension::_bind_methods() {
	ClassDB::bind_method(D_METHOD("IniciarMovimientoPorCamino", "player", "camino"),
						 &NestedExtension::IniciarMovimientoPorCamino);
}

void NestedExtension::_ready() {
	Output("✅ NestedExtension lista y ejecutando _ready()");
}

void NestedExtension::_process(double delta) {
	// Aquí podrías agregar lógica de debug
}

void NestedExtension::set_player_position(CharacterBody2D* self, const Vector2i& cell_pos) {
	Variant layerVar = self->get_meta("tileMapLayer");
	if (layerVar.get_type() != Variant::OBJECT) return;

	TileMapLayer* layer = Object::cast_to<TileMapLayer>(layerVar);
	if (!layer) return;

	Vector2 world_position = layer->map_to_local(cell_pos);
	self->set_position(world_position);
	self->set_meta("gridPosition", cell_pos);
}
void NestedExtension::IniciarMovimientoPorCamino(CharacterBody2D* playerVar, const PackedVector2Array& camino) {
	if (!playerVar) {
		Output("playerVar NO VALIDO");
		return;
	}
	if (camino.size() == 0) {
		Output("Camino vacío");
		return;
	}

	playerVar->set_meta("caminoActual", camino);
	playerVar->set_meta("indiceCaminoActual", 0);
	playerVar->set_meta("moviendose", true);

	Variant layerVar = playerVar->get_meta("tileMapLayer");
	if (layerVar.get_type() == Variant::OBJECT) {
		TileMapLayer* layer = Object::cast_to<TileMapLayer>(layerVar);
		if (layer && camino.size() > 0) {
			Vector2 primeraPos = camino[0];
			Vector2i primeraCelda = Vector2i(primeraPos.x, primeraPos.y);
			set_player_position(playerVar, primeraCelda);
			playerVar->set_meta("indiceCaminoActual", 1);
		}
	}
}

// Register/Unregister
void RegisterNestedExtension() {
	ClassDB::register_class<NestedExtension>();
}

void UnregisterNestedExtension() {
	// No hot reload,no hace falta
}

// Activator
JENOVA_ACTIVATOR(NestedExtension, RegisterNestedExtension, UnregisterNestedExtension)
