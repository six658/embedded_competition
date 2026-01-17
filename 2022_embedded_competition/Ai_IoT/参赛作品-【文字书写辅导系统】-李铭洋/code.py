import cv2
import pygame
import os
import sys


stddir = "standard/"
spldir = "sample/"
cur = 0
characters = os.listdir(spldir)
if len(characters) == 0:
    print("空目录")
    exit(0)
maxindex = len(characters) - 1

class Button:
    def __init__(self, pos, size, msg, color, changeable=True, state=0):
        self.pos = pos
        self.size = size
        self.msg = msg
        self.state = state
        self.color = color
        self.changeable = changeable

    def check_tap(self, pos):
        global cur, maxindex
        if not self.changeable:
            return
        if pos[0] >= self.pos[0] and pos[0] <= self.pos[0] + self.size[0]\
            and pos[1] >= self.pos[1] and pos[1] <= self.pos[1] + self.size[1]:
            self.state = not self.state
            if self.state == 1 and self.msg == "上一个":
                cur = max(cur - 1, 0)
            if self.state == 1 and self.msg == "下一个":
                cur = min(cur + 1, maxindex)

    def set_msg(self, msg):
        self.msg = msg

    def draw(self):
        button_rect = pygame.Rect(*self.pos, *self.size)
        msg_image = pygame.font.SysFont("SimHei", int(self.size[1] * 0.8)).render(\
            self.msg, True, (0, 0, 0))
        msg_image_rect = msg_image.get_rect()
        msg_image_rect.center = button_rect.center
        screen.fill(self.color[self.state], button_rect)
        screen.blit(msg_image, msg_image_rect)


def read_img(path):
    return cv2.imread(path, cv2.IMREAD_GRAYSCALE)


def write_img(path, img):
    cv2.imwrite(path, img)


def calc_similarity(splimg, stdimg):
    if splimg.shape != stdimg.shape:
        splimg = cv2.resize(splimg, (stdimg.shape[1], stdimg.shape[0]))
    
    total = 0
    cnt = 0
    for i in range(stdimg.shape[0]):
        for j in range(stdimg.shape[1]):
            delta = abs(int(splimg[i][j]) - int(stdimg[i][j]))
            if delta < 100 and int(splimg[i][j]) < 100:
                cnt += 1
            if int(splimg[i][j]) < 100:
                total += 1

    cnt = min(cnt * 2, total)
    return cnt / total

def check_mousebutton_events(buttons):
    pos = pygame.mouse.get_pos()
    for button in buttons:
        button.check_tap(pos)


if __name__ == "__main__":

    pygame.init()
    screen = pygame.display.set_mode((800, 660))
    pygame.display.set_caption("汉字打分")
    buttons = []
    buttons.append(Button((500, 100), (200, 100), "0",\
        ((230, 230, 230), (230, 230, 230))))
    buttons.append(Button((500, 350), (200, 50), "上一个",\
        ((200, 200, 200), (100, 100, 100))))
    buttons.append(Button((500, 450), (200, 50), "下一个",\
        ((200, 200, 200), (100, 100, 100))))
    tmp = -1
    while True:
        for event in pygame.event.get():
            if event.type == pygame.MOUSEBUTTONDOWN:
                check_mousebutton_events(buttons)
            elif event.type == pygame.MOUSEBUTTONUP:
                check_mousebutton_events(buttons)
            elif event.type == pygame.QUIT:
                sys.exit(0)

        screen.fill((230, 230, 230))
        splimg = pygame.image.load(spldir + characters[cur])
        stdimg = pygame.image.load(stddir + characters[cur])
        screen.blit(splimg, (50, 20))
        screen.blit(stdimg, (50, 340))
        if tmp != cur:
            tmp = cur
            score = calc_similarity(read_img(spldir + characters[cur]),\
                read_img(stddir + characters[cur]))
            score = round(score * 100, 2)
            buttons[0].set_msg(str(score))
        for button in buttons:
            button.draw()
        pygame.display.flip()
