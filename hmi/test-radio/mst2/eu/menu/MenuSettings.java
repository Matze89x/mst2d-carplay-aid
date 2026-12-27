package mst2.eu.menu;
public class MenuSettings { public static int flips;public static synchronized boolean flipView(){flips++;return (flips&1)==0;} }
