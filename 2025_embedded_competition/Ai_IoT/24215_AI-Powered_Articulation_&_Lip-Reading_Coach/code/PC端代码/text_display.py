import tkinter as tk

class TextDisplay:
    def __init__(self, master):
        self.master = master

    def update(self, message):
        self.text_widget.config(state=tk.NORMAL)
        self.text_widget.insert(tk.END, message + "\n")
        self.text_widget.config(state=tk.DISABLED)