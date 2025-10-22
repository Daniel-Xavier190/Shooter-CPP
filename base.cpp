#include <SDL2/SDL.h>
#include <iostream>
#include <vector>

const int LARGURA = 640;
const int ALTURA = 480;
const float GRAVIDADE = 0.5f;
const float PULO = -10.0f;
const float ACEL = 1.0f;
const float ATRITO = 0.85f;
const float VELOCIDADE_MAX = 6.0f;

std::vector<SDL_Rect> blocos;

void checarColisao (SDL_Rect& player, float& velX, float& velY, bool& noChao, const std::vector<SDL_Rect>& blocos){
	player.x += (int)velX;
	for(auto& bloco : blocos){
		if(SDL_HasIntersection(&player, &bloco)){
			if(velX>0)
				player.x=bloco.x-player.w;
			else if(velX<0)
				player.x=bloco.x+bloco.w;
			velX=0;
			}
		}
	player.y += (int)velY;
	noChao = false;
	for(auto& bloco : blocos){
		if(SDL_HasIntersection(&player, &bloco)){
			if(velY>0){
				player.y=bloco.y-player.h;
				velY = 0;
				noChao = true;
			}
			else if(velY<0){
				player.y=bloco.y+bloco.h;
				velY = 0;
			}
		}
	}
}

struct Projetil{
	float x, y;
	float velX, velY;
	float raio;
}

void carregar_cenario(){
    blocos.push_back({0, ALTURA-50, LARGURA, 50});
    blocos.push_back({200, ALTURA-150, 100, 20});
    blocos.push_back({400, ALTURA-50, 120, 20});
}

int main(int argc, char* argv[]) {
    // Inicializa o SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "Erro ao inicializar SDL: " << SDL_GetError() << std::endl;
        return 1;
    }

    // Cria uma janela
    SDL_Window* window = SDL_CreateWindow(
        "SHooterKnight",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        640, 480,
        SDL_WINDOW_SHOWN
    );

    if (!window) {
        std::cerr << "Erro ao criar janela: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }

    // Cria o renderizador
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        std::cerr << "Erro ao criar renderizador: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Loop principal
    bool rodando = true;
    SDL_Event evento;
    
    SDL_Rect player = {300,380,32,32};
    float velX = 0.0f;
    float velY = 0.0f;
    bool noChao = true;
    
    carregar_cenario();

    while (rodando) {
        // Trata eventos (fechar janela, teclado, etc)
        while (SDL_PollEvent(&evento)) {
            if (evento.type == SDL_QUIT)
                rodando = false;
        }
        
        SDL_PumpEvents();
        const Uint8* teclas = SDL_GetKeyboardState(NULL);
        
        if(teclas[SDL_SCANCODE_RIGHT]){
			velX += ACEL;
		}
		if(teclas[SDL_SCANCODE_LEFT]){
			velX -= ACEL;
		}
		
		if (velX > VELOCIDADE_MAX) velX = VELOCIDADE_MAX;
		if (velX < -VELOCIDADE_MAX) velX = -VELOCIDADE_MAX;
		
		velX *= ATRITO;
		
		if(teclas[SDL_SCANCODE_SPACE] && noChao){
			velY = PULO;
			noChao = false;
		}
		
		velY += GRAVIDADE;
		checarColisao(player, velX, velY, noChao, blocos);

        // Limpa a tela (preto)
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        
        SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
        for(auto& bloco : blocos)
			SDL_RenderFillRect(renderer, &bloco);

        // Desenha um retângulo vermelho
        SDL_SetRenderDrawColor(renderer, 255, 150, 0, 255);
        SDL_RenderFillRect(renderer, &player);

        // Mostra o que foi desenhado
        SDL_RenderPresent(renderer);

        // Limita FPS (simples)
        SDL_Delay(16); // ~60 FPS
    }

    // Finaliza SDL
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
